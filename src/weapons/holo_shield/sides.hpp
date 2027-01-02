// SPDX-License-Identifier: GPL-3.0-or-later
// A standing shield as a flat oval, and whether a line goes through it. No engine calls here.
#pragma once

#include <cstdint>

#include "shared/vec.hpp"

namespace rac3::holo_shield {

struct Side {
    std::uint32_t id = 0;
    Vec at, x, y, z;                     // unit vectors: out of it, along it and up
    float wide = 0.0f, high = 0.0f;      // from its middle

    bool crossed(Vec from, Vec to) const {
        const float before = dot(from - at, x), after = dot(to - at, x);
        if ((before < 0.0f) == (after < 0.0f) || !(wide > 0.0f) || !(high > 0.0f)) return false;
        const Vec through = from + (to - from) * (before / (before - after)) - at;
        const float along = dot(through, y) / wide, up = dot(through, z) / high;
        return along * along + up * up <= 1.0f;
    }
};

}  // namespace rac3::holo_shield
