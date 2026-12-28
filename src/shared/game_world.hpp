// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2's collision and mobys, for the missiles. Lines go through the game's own CollLine
// (func_002761F8 in rac2-decomp), as its own rockets' do; the SDK's collision_line has no RAC2 form.
#pragma once

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "openrac/mod.hpp"

#include "shared/damage.hpp"
#include "shared/game_function.hpp"
#include "shared/hero.hpp"
#include "shared/pose.hpp"
#include "shared/targeting.hpp"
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
        m_settle = find_function<Settle>(mod, "func_002A0F48", "func_002A1D80", "002A1928");
        m_result = disc == "ntsc2" ? 0x001BAF00 : 0x001BAF80;
    }

    bool shot(Vec from, Vec to, Contact& contact) override { return shot_past(from, to, {}, contact); }

    // The same for one that is going through `ignored`, if that is a moby still.
    bool shot_past(Vec from, Vec to, Target ignored, Contact& contact) {
        const std::uint32_t through = address(ignored.slot);
        if (!line(from, to, 0, through != 0 && identity(through) == ignored.identity ? through : m_hero.body())) return false;
        const openrac::gaddr result = m_mod.relocate(m_result);
        const auto moby = m_mod.memory().read<std::uint32_t>(result + 0x18);
        if (moby != 0) {
            if (moby == m_hero.body() || moby == m_hero.held_gun()) return false;
        } else if (m_mod.memory().read<std::int32_t>(result + 0x1C) <= 0) {
            return false;  // a face shots go through
        }
        contact.point = hit_point(from, to);
        contact.moby = moby != 0 ? m_mod.moby_slot_of(moby) : -1;
        contact.normal = hit_normal(from - to);
        return true;
    }

    bool ground(Vec from, Vec to, Vec& point) override {
        if (!line(from, to, 2, 0)) return false;
        point = hit_point(from, to);
        return true;
    }

    // Whether the level alone is between two places, and where.
    bool wall(Vec from, Vec to, Contact& contact) {
        if (!line(from, to, 2, 0)) return false;
        contact = {hit_point(from, to), -1, hit_normal(from - to)};
        return true;
    }

    // Everything splash can reach. RAC3 asks its collision for the mobys in a sphere; here they are
    // the live mobys that have a collision mesh, by their bounding spheres.
    std::vector<Body> bodies() const {
        std::vector<Body> all;
        each_moby([&](int slot, std::uint32_t at) {
            if (read<std::uint32_t>(at + 0x98) == 0) return;
            const bool enemy = is_enemy(at) && target_record(at) != 0;
            all.push_back({slot, vec(at) * (1.0f / 1024.0f), read<float>(at + 0x0C) / 1024.0f, enemy, is_breakable(at)});
        });
        return all;
    }

    // Everything a gun may aim at: the enemies and breakables drawn last frame (gun_aim_target's
    // rules, with the fields SelectBestTargetInCone has them in).
    std::vector<Candidate> candidates() const {
        std::vector<Candidate> all;
        each_moby([&](int slot, std::uint32_t at) {
            const std::uint32_t record = target_record(at);
            if (record == 0 || !drawn(at)) return;
            const bool breakable = is_breakable(at);
            if (!breakable && (!is_enemy(at) || !(read<float>(record) > 0.0f))) return;
            all.push_back({{slot, identity(at)}, aim_point(at, record), read<float>(at + 0x0C) / 1024.0f, breakable,
                           read<float>(record)});
        });
        return all;
    }

    // Every enemy that could be hit, in the picture or not. Out of the picture, one its
    // level has taken the collision from does not count: it is not in play.
    std::vector<Candidate> enemies() const {
        std::vector<Candidate> all;
        each_moby([&](int slot, std::uint32_t at) {
            const std::uint32_t record = target_record(at);
            if (record == 0 || is_breakable(at) || !is_enemy(at) || !(read<float>(record) > 0.0f)) return;
            if (!drawn(at) && read<std::uint32_t>(at + 0x98) == 0) return;
            all.push_back({{slot, identity(at)}, aim_point(at, record), read<float>(at + 0x0C) / 1024.0f, false,
                           read<float>(record)});
        });
        return all;
    }

    bool find(Target target, Vec& place, Vec& aim) override {
        const std::uint32_t at = address(target.slot);
        if (at == 0 || identity(at) != target.identity) return false;
        if (read<std::uint8_t>(at + 0x20) >= 0x80 || !drawn(at)) return false;
        const std::uint32_t record = target_record(at);
        if (record == 0 || !(read<float>(record) > 0.0f)) return false;
        place = vec(at + 0x10);
        aim = aim_point(at, record);
        return true;
    }

    // Where a gun would aim at it, in the picture or not and whatever its health.
    bool aim(Target target, Vec& at) const {
        const std::uint32_t moby = address(target.slot);
        if (moby == 0 || identity(moby) != target.identity || read<std::uint8_t>(moby + 0x20) >= 0x80) return false;
        const std::uint32_t record = target_record(moby);
        at = record != 0 ? aim_point(moby, record) : vec(moby + 0x10);
        return true;
    }

    // RAC3's test for the best target: a line that sees through what its flags (0x12) let it, and
    // through the target itself.
    bool sees(Vec from, const Candidate& c) const { return !line(from, c.aim, 0x12, address(c.target.slot)); }

    // Where the moby of a slot is, counted from the hero's own. 0 for none.
    std::uint32_t address(int slot) const {
        const std::uint32_t body = m_hero.body();
        const int own = body != 0 ? m_mod.moby_slot_of(body) : -1;
        if (own < 0 || slot < 0) return 0;
        return body + static_cast<std::uint32_t>(slot - own) * kMobySize;
    }

    // Its class and the number the game gave it when it was made.
    std::uint32_t identity(std::uint32_t moby) const {
        return static_cast<std::uint32_t>(read<std::uint16_t>(moby + 0xAA)) << 16 | read<std::uint16_t>(moby + 0xB2);
    }
    bool is_enemy(std::uint32_t moby) const {
        const auto kind = read<std::uint32_t>(moby + 0x24);
        return in_memory(kind) && read<std::int16_t>(kind + 0x46) == 5;
    }
    // moby_is_in_special_class_range: a crate or the like.
    bool is_breakable(std::uint32_t moby) const { return read<std::uint16_t>(moby + 0xAA) - 500u < 41u; }
    // moby_get_private_value_0: its health, and at +0x10 how high up to aim. 0 for a moby without.
    std::uint32_t target_record(std::uint32_t moby) const {
        const auto own = read<std::uint32_t>(moby + 0x68);
        if ((read<std::uint16_t>(moby + 0x34) & 0x20) == 0 || !in_memory(own)) return 0;
        const auto record = read<std::uint32_t>(own);
        return in_memory(record) ? record : 0;
    }
    // Its own update does not run: something holds it.
    bool still(std::uint32_t moby) const { return (read<std::uint16_t>(moby + 0x34) & 2) != 0; }
    Pose pose(std::uint32_t moby) const { return {vec(moby + 0x10), vec(moby + 0xF0), read<float>(moby + 0x2C)}; }
    // Puts it there. What the game's own loop then does for a moby (moby_update_live_mobys: its
    // matrix, bounding sphere and place in the collision grid) it does not do for one held still.
    void put(std::uint32_t moby, const Pose& p) const {
        const openrac::Memory memory = m_mod.memory();
        const float place[3] = {p.place.x, p.place.y, p.place.z}, angles[3] = {p.angles.x, p.angles.y, p.angles.z};
        memory.write(moby + 0x10, place);
        memory.write(moby + 0xF0, angles);
        memory.write(moby + 0x2C, p.scale);
        if (m_settle != nullptr) m_settle(static_cast<int>(moby));
    }
    Vec vec(std::uint32_t at) const { return {read<float>(at), read<float>(at + 4), read<float>(at + 8)}; }
    static bool in_memory(std::uint32_t at) { return at != 0 && at % 4 == 0 && at < 0x02000000 - 0x100; }

private:
    using Line = int (*)(int from, int to, int flags, int ignored_moby, int damage);
    using Settle = void (*)(int moby);
    static constexpr std::uint32_t kMobySize = 0x100;

    template <class T>
    T read(std::uint32_t at) const {
        return m_mod.memory().read<T>(at);
    }
    // Every live moby that is not hidden, a scene's, the hero or his gun.
    template <class Use>
    void each_moby(Use use) const {
        const std::uint32_t first = address(0), gun = m_hero.held_gun();
        if (first == 0) return;
        for (const openrac_moby& m : m_mod.moby_list()) {
            constexpr std::uint32_t kNot = OPENRAC_MOBY_DEAD | OPENRAC_MOBY_SCENE | OPENRAC_MOBY_HIDDEN;
            if (m.slot < 0 || (m.flags & kNot) != 0 || m.state >= 0x80) continue;
            const std::uint32_t at = first + static_cast<std::uint32_t>(m.slot) * kMobySize;
            if (at != m_hero.body() && at != gun) use(m.slot, at);
        }
    }

    bool drawn(std::uint32_t moby) const { return read<std::uint8_t>(moby + 0x31) != 0; }
    Vec aim_point(std::uint32_t moby, std::uint32_t record) const {
        return vec(moby + 0x10) + vec(moby + 0xE0) * read<float>(record + 0x10);
    }

    // Meets nothing outside of play, or from or to a place that is not a number.
    bool line(Vec from, Vec to, int flags, std::uint32_t ignored) const {
        if (!in_play(m_mod) || !std::isfinite(length(from)) || !std::isfinite(length(to))) return false;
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

    // g_coll_hit_normal, or `otherwise` where there is none.
    Vec hit_normal(Vec otherwise) const {
        const Vec normal = vec(m_mod.relocate(m_result) + 0x40);
        const float n = length(normal);
        return std::isfinite(n) && n > 1e-6f ? normal : otherwise;
    }

    const openrac::Mod& m_mod;
    const Hero& m_hero;
    Line m_line = nullptr;
    Settle m_settle = nullptr;
    std::uint32_t m_result = 0;
    bool m_warned = false;
};

}  // namespace rac3
