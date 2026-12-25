// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2's own bounce, CollideSweptSphere in rac2-decomp, as its bouncing shots use it.
#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>

#include "openrac/mod.hpp"

#include "shared/bounce.hpp"
#include "shared/game_function.hpp"
#include "shared/hero.hpp"

namespace rac3 {

class GameBounce {
public:
    GameBounce(const openrac::Mod& mod, const Hero& hero) : m_mod(mod), m_hero(hero) {
        // Each disc's names, from OpenRAC's release_names.json.
        m_sweep = find_function<Collide>(mod, "func_002FE9D0", "func_002FF860", "002FFA28");
        if (m_sweep == nullptr) mod.error("shots will not bounce: this OpenRAC has no CollideSweptSphere");
    }

    // The hero and the gun he holds do not count.
    Swept sweep(const Sweep& s) const {
        Swept out;
        out.at = s.to, out.velocity = s.velocity;
        const std::uint32_t body = m_hero.body();
        if (m_sweep == nullptr || body == 0 || !in_play(m_mod)) return out;
        if (!std::isfinite(length(s.from)) || !std::isfinite(length(s.to))) return out;
        Request r{};
        put(r.normal, s.from), put(r.position, s.to), put(r.velocity, s.velocity);
        r.position[3] = 1.0f;
        r.moby = body;
        r.radius = s.radius;
        r.bounce = s.keep;
        r.min_facing = 1.5f;  // it bounces whatever the slope
        r.flags = s.flags;
        r.surface = -1;
        const openrac::StackFrame room(m_mod, sizeof r);
        const openrac::Memory memory = m_mod.memory();
        memory.write(room.address(), r);
        if (m_sweep(static_cast<int>(room.address())) == 0) return out;
        r = memory.read<Request>(room.address());
        if (r.moby != 0 && (r.moby == body || r.moby == m_hero.held_gun())) return out;
        const Vec at = get(r.position), velocity = get(r.velocity), normal = get(r.normal);
        // Something else than what is asked for would throw it out of the level.
        if (!std::isfinite(length(at)) || !std::isfinite(length(velocity)) || !(length(normal) > 0.5f && length(normal) < 1.5f)) return out;
        out.hit = true;
        out.at = at, out.velocity = velocity, out.normal = unit(normal);
        out.moby = r.moby != 0 ? m_mod.moby_slot_of(r.moby) : -1;
        out.surface = r.surface;
        return out;
    }

private:
    using Collide = int (*)(int sphere);
    // Its SweptSphere.
    struct Request {
        float normal[4];  // the place it comes from, at first
        float position[4], velocity[4];
        std::uint32_t moby, ignored;
        std::int32_t ignored_count;
        float radius, bounce, min_facing;
        std::int32_t unused, flags, slides_on_creatures, surface, use_offset;
        float offset;
    };
    static_assert(offsetof(Request, moby) == 0x30 && offsetof(Request, radius) == 0x3C && offsetof(Request, flags) == 0x4C &&
                  offsetof(Request, surface) == 0x54 && sizeof(Request) == 0x60);

    static void put(float (&to)[4], Vec v) { to[0] = v.x, to[1] = v.y, to[2] = v.z, to[3] = 0.0f; }
    static Vec get(const float (&v)[4]) { return {v[0], v[1], v[2]}; }

    const openrac::Mod& m_mod;
    const Hero& m_hero;
    Collide m_sweep = nullptr;
};

}  // namespace rac3
