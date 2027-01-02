// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3 mode: the original game's values.
#pragma once

#include "weapons/flux_rifle/balance.hpp"

namespace rac3::flux_rifle {

constexpr Balance kRac3Balance = {
    // authentic, all from rows 111 to 115 of the weapon table.
    /* damage */ {15.0f, 20.0f, 25.0f, 80.0f, 140.0f},
    /* max_ammo */ {10, 12, 12, 12, 15},
    /* starting_ammo */ 10,
    /* xp_points */ {200, 800, 2300, 5200},  // 200, 600, 1500 and 2900 for one level after the other
    // RAC2-adjusted: RAC2's kills are worth far less than RAC3's. The Rift Inducer's.
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 1,                      // authentic
    /* price, ammo_price */ 75000, 50,       // authentic
    // approximation: where RAC3 first sells it was not found.
    /* vendor_planet */ 0,
};

}  // namespace rac3::flux_rifle
