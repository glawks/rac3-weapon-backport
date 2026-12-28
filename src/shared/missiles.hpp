// SPDX-License-Identifier: GPL-3.0-or-later
// Missiles simulated by the mod, with the flight RAC3's missiles have: a straight course with a
// corkscrew around it, and a pull towards the target once it is close (ryno_missile_update,
// func_L01_00384518, and its V2 form func_L01_003DD0F8 in rac3-decomp). They end on what they meet.
// No engine calls here, so tests can run it.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/vec.hpp"
#include "shared/world.hpp"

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

// What a missile does when it ends on something, and for whom.
struct Warhead {
    std::uint32_t weapon = 0;  // whose hits they are: the framework's handle
    float direct = 0.0f;       // to what it met
    float splash = 0.0f;       // to everything within `radius`
    float radius = 0.0f;
    // Above 0, `radius` is only for enemies. Anything else in it, or nothing at all, sets off a blast
    // this wide, with the same damage to all in it (ryno_seeker_blast, func_L01_003DDDA8).
    float blast = 0.0f;
};

struct Missile {
    Vec position;
    Vec before;                          // where it was a tick ago
    bool outside = false;                // it left the level's space
    Vec forward, side, up;               // the way it points: unit vectors
    Vec course;                          // unit vector
    float speed = 0.0f;
    float turn = 0.0f;                   // radians
    float spin = 0.0f, spin_rate = 0.0f; // radians, radians a second
    float delay = 0.0f;                  // seconds left at the gun: not flying, and not to be drawn
    float life = 0.0f;
    float range = 0.0f;
    Target target;                       // none once it is lost: a missile never takes another
    bool gathers = false;                // pulled to `rally` all the way
    Vec rally;
    Warhead warhead;
    std::size_t level = 0;               // the weapon's when it was fired, from 0
    int look = -1;                       // for whoever draws it

    bool waiting() const { return delay > 0.0f; }
};

class Missiles {
public:
    explicit Missiles(std::uint32_t seed = 1) : m_random(seed != 0 ? seed : 1) {}

    // The reference holds until the next launch or tick.
    Missile& launch(const MissileKind& kind, const Warhead& warhead, Vec from, Vec course, Target target = {});

    // One game tick. `gun` is where waiting missiles leave from. The ones that met something are
    // taken out after `met(missile, contact)`, and every one that is over after `gone(missile)`.
    template <class Met, class Gone>
    void tick(float seconds, Vec hero, Vec gun, World& world, Met met, Gone gone) {
        std::size_t kept = 0;
        for (Missile& m : m_all) {
            Contact contact;
            const End end = step(m, seconds, hero, gun, world, contact);
            if (end == End::None) {
                m_all[kept++] = m;
                continue;
            }
            if (end == End::Met) met(m, contact);
            gone(m);
        }
        m_all.resize(kept);
    }

    std::vector<Missile>& all() { return m_all; }
    void clear() { m_all.clear(); }

private:
    float random(float from, float to);
    enum class End { None, Over, Met };
    static End step(Missile& m, float seconds, Vec hero, Vec gun, World& world, Contact& contact);

    std::vector<Missile> m_all;
    std::uint32_t m_random;
};

}  // namespace rac3
