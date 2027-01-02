// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3 mode: the original game's values.
#pragma once

#include "weapons/n60_storm/balance.hpp"

namespace rac3::n60_storm {

constexpr Balance kRac3Balance = {
    // authentic, all from rows 47 to 51 of the weapon table.
    /* damage */ {1.5f, 1.75f, 2.0f, 2.5f, 3.5f},
    /* max_ammo */ {150, 175, 200, 225, 300},
    /* starting_ammo */ 150,
    /* xp_points */ {200, 700, 2200, 5500},     // 200, 500, 1500 and 3300 for one level after the other
    // RAC2-adjusted: RAC2's kills are worth far less than RAC3's. The Rift Inducer's.
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 15,                        // authentic
    /* price, ammo_price */ 15000, 2,           // authentic
    // approximation: where RAC3 first sells it is not in the data that was read. Every vendor, from the start.
    /* vendor_planet */ 0,
};

}  // namespace rac3::n60_storm
