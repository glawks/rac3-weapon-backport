// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3 mode: the original game's values, as far as they are known.
#pragma once

#include "weapons/rift_inducer/balance.hpp"

namespace rac3::rift_inducer {

constexpr Balance kRac3Balance = {
    /* max_ammo */ {8, 8, 10, 10, 12},           // authentic
    /* starting_ammo */ 8,                       // placeholder: full
    /* xp_points */ {2000, 5000, 9000, 14000},   // placeholder
    /* crate_ammo */ 1,                          // placeholder: the framework's least
};

}  // namespace rac3::rift_inducer
