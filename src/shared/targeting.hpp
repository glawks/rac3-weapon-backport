// SPDX-License-Identifier: GPL-3.0-or-later
// Picks a gun's targets as RAC3 does (gun_aim_target, func_L01_004501E8 in rac3-decomp). RAC2's own
// guns do nearly the same (SelectBestTargetInCone, func_002AF580). No engine calls here.
#pragma once

#include <cstddef>
#include <functional>
#include <vector>

#include "shared/vec.hpp"
#include "shared/world.hpp"

namespace rac3 {

struct Candidate {
    Target target;
    Vec aim;          // where to aim at it
    float radius;     // of its bounding sphere
    bool breakable;   // a crate or the like, which comes after every enemy
    float health = 0.0f;
};

struct Cone {
    float range;       // units
    float near, far;   // half angles in radians, sideways and up or down: at the gun, and at the range's end
    bool all_round = false;  // no limit sideways
    float near_up = 0.0f, far_up = 0.0f;  // up or down, where that is another: 0 for the same
};

// The candidates in the cone, the best first, at most `most`. The best is the first in `sees` (nothing
// between the gun and its aim point); the ones after it are not checked, as in RAC3. With none in
// sight there is none at all.
std::vector<Candidate> pick_targets(Vec from, Vec direction, const Cone& cone, const std::vector<Candidate>& candidates,
                                    std::size_t most, const std::function<bool(const Candidate&)>& sees);

}  // namespace rac3
