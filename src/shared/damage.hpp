// SPDX-License-Identifier: GPL-3.0-or-later
// Who a missile hurts when it ends on something, and how much. No engine calls here.
#pragma once

#include <cstdint>
#include <vector>

#include "shared/missiles.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"

namespace rac3 {

// The kinds of hit RAC2's own homing rockets post: the RYNO II's direct hit (rac2-decomp
// homing_l00_shot_update_3) and the area hit of moby_queue_knockback_for_nodes.
constexpr std::uint32_t kDirectHit = 0x830000;
constexpr std::uint32_t kSplashHit = 0x810000;

// Something splash can reach: its slot and its bounding sphere.
struct Body {
    int slot;
    Vec centre;
    float radius;
    bool enemy = false;
    bool breakable = false;
};

struct Hit {
    int slot;
    std::uint32_t mask;
    float damage;
    Vec direction;  // a unit vector: the game's shove
};

// The hits of `missile`, which ended at `contact`. The game keeps only the strongest hit a moby takes
// in a tick, so whoever is hit directly loses nothing to the splash and gains nothing from it.
std::vector<Hit> hits_of(const Missile& missile, const Contact& contact, const std::vector<Body>& bodies);

}  // namespace rac3
