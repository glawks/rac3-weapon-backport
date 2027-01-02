// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3 mode.
#pragma once

#include "weapons/plasma_whip/balance.hpp"

namespace rac3::plasma_whip {

constexpr Balance kRac3Balance = {
    // authentic: rows 127 to 131 of the weapon table.
    /* damage */ {2.0f, 2.5f, 3.5f, 5.0f, 7.0f},
    /* max_ammo */ {25, 30, 35, 40, 50},
    /* starting_ammo */ 25,
    /* xp_points */ {200, 1000, 2800, 6100},    // 200, 800, 1800 and 3300 for one level after the other
    // RAC2-adjusted: RAC2's kills are worth far less than RAC3's. The Rift Inducer's.
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 3,                         // authentic
    /* price, ammo_price */ 7500, 3,            // authentic
    /* vendor_planet */ 0,                      // approximation: where RAC3 sells it first was not found
};

}  // namespace rac3::plasma_whip
