// SPDX-License-Identifier: GPL-3.0-or-later
// Missiles simulated by the mod, with the flight RAC3's missiles have: a straight course with a
// corkscrew around it (ryno_missile_update, func_L01_00384518, and its V2 form func_L01_003DD0F8 in
// rac3-decomp). They hit nothing and seek nothing yet. No engine calls here, so tests can run it.
#pragma once

#include <cstdint>
#include <vector>

#include "shared/vec.hpp"

namespace rac3 {

// What a weapon's missiles have in common.
struct MissileKind {
    float speed;                         // units a second
    float turn_min, turn_max;            // degrees between the course and the way it points
    float spin_min, spin_max;            // degrees a second around the course, either way round
    float delay_max;                     // seconds it may wait at the gun before it leaves
    float life;                          // seconds, once it has left
    float range;                         // units from the hero
};

struct Missile {
    Vec position;
    Vec forward, side, up;               // the way it points: unit vectors
    Vec course;                          // unit vector
    float speed = 0.0f;
    float turn = 0.0f;                   // radians
    float spin = 0.0f, spin_rate = 0.0f; // radians, radians a second
    float delay = 0.0f;                  // seconds left at the gun: not flying, and not to be drawn
    float life = 0.0f;
    float range = 0.0f;
    int prop = -1;                       // for whoever draws it

    bool waiting() const { return delay > 0.0f; }
};

class Missiles {
public:
    explicit Missiles(std::uint32_t seed = 1) : m_random(seed != 0 ? seed : 1) {}

    void launch(const MissileKind& kind, Vec from, Vec course);

    // One game tick. `gun` is where waiting missiles leave from. The ones whose time or range is over
    // are taken out, after `gone(missile)`.
    template <class Gone>
    void tick(float seconds, Vec hero, Vec gun, Gone gone) {
        std::size_t kept = 0;
        for (Missile& m : m_all) {
            if (step(m, seconds, hero, gun)) {
                m_all[kept++] = m;
            } else {
                gone(m);
            }
        }
        m_all.resize(kept);
    }

    std::vector<Missile>& all() { return m_all; }
    void clear() { m_all.clear(); }

private:
    float random(float from, float to);
    // False when it is over.
    static bool step(Missile& m, float seconds, Vec hero, Vec gun);

    std::vector<Missile> m_all;
    std::uint32_t m_random;
};

}  // namespace rac3
