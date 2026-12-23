// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3 mode: the original game's values.
#pragma once

#include "weapons/rift_inducer/balance.hpp"

namespace rac3::rift_inducer {

constexpr Balance kRac3Balance = {
    /* max_ammo */ {8, 8, 10, 10, 12},          // authentic, +0x8A
    /* starting_ammo */ 8,                      // authentic, +0x8E
    /* xp_points */ {800, 2400, 6400, 12400},   // authentic, +0x68
    /* crate_ammo */ 1,                         // authentic, +0x88
};

}  // namespace rac3::rift_inducer
