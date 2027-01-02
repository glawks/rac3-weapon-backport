// SPDX-License-Identifier: GPL-3.0-or-later
// What the ducks and their eggs need of the game, so that tests can stand in for it.
#pragma once

#include <vector>

#include "shared/bounce.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"

namespace rac3::qwack_o_ray {

struct Foe {
    Target target;
    Vec place, aim;       // where it stands, and where to aim at it
    float radius = 0.0f;  // of its bounding sphere, about `centre`
    Vec centre;
    bool breakable = false;  // a crate or the like
};

struct Master {
    Vec at, forward, side, up;  // the hero: where he stands, and unit vectors
    bool looks = false;         // in first person
};

// What is heard from a duck or an egg.
enum class Cry { Quack, Ends, Bounce, Burst, Peck };

class Field {
public:
    virtual ~Field() = default;
    // The first thing a shot from `from` to `to` meets. The hero does not count.
    virtual bool meets(Vec from, Vec to, Contact& contact) = 0;
    // Whether the level alone is between two places, and where.
    virtual bool wall(Vec from, Vec to, Contact& contact) = 0;
    virtual Swept sweep(const Sweep& ball) = 0;
    // Every live enemy and every crate in the picture.
    virtual const std::vector<Foe>& foes() = 0;
    // Where to aim at it now. False when it is gone.
    virtual bool follow(Target target, Vec& aim) = 0;
    // Whether what is under `at` kills who stands on it, or is a liquid.
    virtual bool hazard(Vec at) = 0;
    virtual void hurt(int slot, float damage, Vec from, Vec way) = 0;
    // Every enemy and crate within `reach`.
    virtual void hurt_around(Vec centre, float reach, float damage) = 0;
    // The same each tick it lasts, which one victim feels only now and then.
    virtual void peck(Vec centre, float reach, float damage) = 0;
    virtual void cry(Cry cry, bool strong, Vec at) = 0;
};

}  // namespace rac3::qwack_o_ray
