// SPDX-License-Identifier: GPL-3.0-or-later
// What a missile can meet. The game answers through World, so tests can stand in for it.
#pragma once

#include <cstdint>

#include "shared/vec.hpp"

namespace rac3 {

struct Contact {
    Vec point;
    int moby = -1;  // the slot of the moby it met, -1 for the level
};

class World {
public:
    virtual ~World() = default;
    // The first thing a shot from `from` to `to` meets. The hero and the gun he holds do not count.
    virtual bool shot(Vec from, Vec to, Contact& contact) = 0;
    // The first ground from `from` down to `to`.
    virtual bool ground(Vec from, Vec to, Vec& point) = 0;
};

}  // namespace rac3
