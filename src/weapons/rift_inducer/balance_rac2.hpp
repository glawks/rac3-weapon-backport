// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2 mode, the default.
#pragma once

#include "weapons/rift_inducer/balance.hpp"

namespace rac3::rift_inducer {

constexpr Balance kRac2Balance = {
    /* max_ammo */ {8, 8, 10, 10, 12},          // RAC3's own
    /* starting_ammo */ 8,                      // RAC3's own
    /* xp_points */ {800, 2400, 6400, 12400},   // RAC3's own, not tuned for RAC2 yet
    /* crate_ammo */ 1,                         // RAC3's own
};

}  // namespace rac3::rift_inducer
