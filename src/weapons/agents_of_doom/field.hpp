// SPDX-License-Identifier: GPL-3.0-or-later
// What the agents and all they shoot need of the game, so that tests can stand in for it.
#pragma once

#include <cstddef>
#include <vector>

#include "shared/vec.hpp"
#include "shared/world.hpp"

namespace rac3::agents_of_doom {

struct Foe {
    Target target;
    Vec place, aim;       // where it stands, and where to aim at it
    float radius = 0.0f;  // of its bounding sphere, about `centre`
    Vec centre;
};

struct Master {
    Vec at, forward, side, up;  // the hero: where he stands, and unit vectors
};

enum class Noise { Empty, Spawn, Step, OtherStep, Bullet, Rocket, Burst };

class Field {
public:
    virtual ~Field() = default;
    // The first thing from `from` to `to`, or within `radius` of `to`. The hero does not count.
    virtual bool meets(Vec from, Vec to, float radius, Contact& contact) = 0;
    // Whether the level alone is between two places, and where.
    virtual bool wall(Vec from, Vec to, Contact& contact) = 0;
    // Whether nothing but `past` is between two places.
    virtual bool clear(Vec from, Vec to, Target past) = 0;
    // Every live enemy in the picture.
    virtual const std::vector<Foe>& foes() = 0;
    // Where to aim at it now. False when it is gone.
    virtual bool follow(Target target, Vec& aim) = 0;
    // Whether what is under `at` kills who stands on it, or is a liquid.
    virtual bool hazard(Vec at) = 0;
    // Whether the eye sees `at`.
    virtual bool in_view(Vec at) = 0;
    // Hurts everything within `reach` of `centre`, and `direct` (a slot, -1 for none) in any case.
    virtual void hurt(Vec centre, float reach, int direct, float damage, Vec way) = 0;
    // The same each tick of a blast, which one victim feels only now and then.
    virtual void blast(Vec centre, float reach, float damage) = 0;
    virtual void noise(Noise noise, Vec at) = 0;
};

}  // namespace rac3::agents_of_doom
