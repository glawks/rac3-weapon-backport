// SPDX-License-Identifier: GPL-3.0-or-later
// A ball that bounces off what it meets: RAC3's shot_bounce_resolve, whose RAC2 form is CollideSweptSphere.
// No engine calls here: game_bounce.hpp asks the game.
#pragma once

#include "shared/vec.hpp"

namespace rac3 {

struct Sweep {
    Vec from, to;
    Vec velocity;
    float radius = 0.0f;
    float keep = 1.0f;  // the part of its speed into the surface that it leaves with
    int flags = 0;      // of the game's collision
};

struct Swept {
    bool hit = false;
    Vec at, velocity;   // after it
    Vec normal;         // of the surface, a unit vector
    int moby = -1;      // the slot of the moby it met, -1 for the level
    int surface = -1;   // the material, -1 for none
};

// What the games' material_class makes of a material: 2 and 1 are the ones a mine does not bounce on.
constexpr int material_class(int surface) {
    if (surface == 0 || surface == 13 || surface == 14) return 2;
    if (surface == 1 || surface == 3 || surface == 11 || surface == 12) return 1;
    return 0;
}

}  // namespace rac3
