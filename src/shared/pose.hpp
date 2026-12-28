// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "shared/vec.hpp"

namespace rac3 {

// Where a moby is and how it is turned (radians about x, y and z), and its scale.
struct Pose {
    Vec place, angles;
    float scale = 1.0f;
};

}  // namespace rac3
