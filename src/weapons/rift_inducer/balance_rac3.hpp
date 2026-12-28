// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3 mode: the original game's values.
#pragma once

#include "weapons/rift_inducer/balance.hpp"

namespace rac3::rift_inducer {

constexpr Balance kRac3Balance = {
    /* damage */ {50.0f, 65.0f, 75.0f, 85.0f, 100.0f},  // authentic, +0x6C
    /* max_ammo */ {8, 8, 10, 10, 12},          // authentic, +0x8A
    /* starting_ammo */ 8,                      // authentic, +0x8E
    /* xp_points */ {800, 2400, 6400, 12400},   // authentic, +0x68
    // RAC2-adjusted: RAC2's kills are worth far less than RAC3's. The same as in RAC2 mode, which gives
    // about 41 kills to V2 and 640 to V5.
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 1,                         // authentic, +0x88
    /* price, ammo_price */ 180000, 100,        // authentic, +0x7C and +0x84
    // approximation: RAC3 sells it from Holostar Studios, its level 13. This is RAC2's.
    /* vendor_planet */ 13,                     // Boldan
};

}  // namespace rac3::rift_inducer
