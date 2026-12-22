// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2's collision and mobys, for the missiles. Lines go through the game's own CollLine
// (func_002761F8 in rac2-decomp), as its own rockets' do; the SDK's collision_line has no RAC2 form.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "openrac/mod.hpp"

#include "shared/damage.hpp"
#include "shared/hero.hpp"
#include "shared/world.hpp"

namespace rac3 {

class GameWorld final : public World {
public:
    // Throws openrac::Error when this port has no CollLine.
    GameWorld(const openrac::Mod& mod, const Hero& hero) : m_mod(mod), m_hero(hero) {
        // Each disc's names, from OpenRAC's release_names.json and rac2_version.h.
        const std::string disc(mod.version());
        m_line = mod.required_function<Line>(disc == "ntsc"  ? "func_002761F8"
                                             : disc == "pal" ? "func_00276098"
                                                             : "func_00276208");
        m_result = disc == "ntsc2" ? 0x001BAF00 : 0x001BAF80;
    }

    bool shot(Vec from, Vec to, Contact& contact) override {
        if (!line(from, to, 0, m_hero.body())) return false;
        const openrac::gaddr result = m_mod.relocate(m_result);
        const auto moby = m_mod.memory().read<std::uint32_t>(result + 0x18);
        if (moby != 0) {
            if (moby == m_hero.body() || moby == m_hero.held_gun()) return false;
        } else if (m_mod.memory().read<std::int32_t>(result + 0x1C) <= 0) {
            return false;  // a face shots go through
        }
        contact.point = hit_point(from, to);
        contact.moby = moby != 0 ? m_mod.moby_slot_of(moby) : -1;
        return true;
    }

    bool ground(Vec from, Vec to, Vec& point) override {
        if (!line(from, to, 2, 0)) return false;
        point = hit_point(from, to);
        return true;
    }

    // Everything splash can reach. RAC3 asks its collision for the mobys in a sphere; here they are
    // the live mobys that have a collision mesh, by their bounding spheres.
    std::vector<Body> bodies() const {
        std::vector<Body> all;
        const std::uint32_t body = m_hero.body(), gun = m_hero.held_gun();
        const int own = body != 0 ? m_mod.moby_slot_of(body) : -1;
        if (own < 0) return all;
        const std::uint32_t table = body - static_cast<std::uint32_t>(own) * kMobySize;
        const openrac::Memory memory = m_mod.memory();
        for (const openrac_moby& m : m_mod.moby_list()) {
            constexpr std::uint32_t kNot = OPENRAC_MOBY_DEAD | OPENRAC_MOBY_SCENE | OPENRAC_MOBY_HIDDEN;
            if (m.slot < 0 || (m.flags & kNot) != 0 || m.state >= 0x80) continue;
            const std::uint32_t at = table + static_cast<std::uint32_t>(m.slot) * kMobySize;
            if (at == body || at == gun || memory.read<std::uint32_t>(at + 0x98) == 0) continue;
            const auto sphere = [&](std::uint32_t i) { return memory.read<float>(at + i * 4) / 1024.0f; };
            all.push_back({m.slot, {sphere(0), sphere(1), sphere(2)}, sphere(3)});
        }
        return all;
    }

private:
    using Line = int (*)(int from, int to, int flags, int ignored_moby, int damage);
    static constexpr std::uint32_t kMobySize = 0x100;

    bool line(Vec from, Vec to, int flags, std::uint32_t ignored) const {
        const openrac::StackFrame room(m_mod, 32);
        const float points[8] = {from.x, from.y, from.z, 0.0f, to.x, to.y, to.z, 0.0f};
        m_mod.memory().write(room.address(), points);
        const int at = static_cast<int>(room.address());
        return m_line(at, at + 16, flags, static_cast<int>(ignored), 0) != 0;
    }

    // Where the last line ended. A place that is not on the line would mean the record is not where
    // this mod looks: `to` serves then.
    Vec hit_point(Vec from, Vec to) {
        const openrac::gaddr at = m_mod.relocate(m_result) + 0x20;
        const openrac::Memory memory = m_mod.memory();
        const Vec point = {memory.read<float>(at), memory.read<float>(at + 4), memory.read<float>(at + 8)};
        const float around = length(point - from) + length(point - to);
        if (around <= length(to - from) + 0.1f) return point;
        if (!m_warned) {
            m_warned = true;
            m_mod.error("the game's collision result is not where this mod expects it on this disc");
        }
        return to;
    }

    const openrac::Mod& m_mod;
    const Hero& m_hero;
    Line m_line = nullptr;
    std::uint32_t m_result = 0;
    bool m_warned = false;
};

}  // namespace rac3
