// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3 mode: the original game's values.
#pragma once

#include "weapons/disc_blade/balance.hpp"

namespace rac3::disc_blade {

constexpr Balance kRac3Balance = {
    // authentic, all from rows 79 to 83 of the weapon table.
    /* damage */ {25.0f, 30.0f, 35.0f, 40.0f, 45.0f},
    /* max_ammo */ {25, 25, 25, 25, 25},
    /* starting_ammo */ 25,
    /* xp_points */ {700, 2100, 6100, 12100},
    // RAC2-adjusted: RAC2's kills are worth far less than RAC3's. The Rift Inducer's.
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 2,                         // authentic
    /* price, ammo_price */ 175000, 10,         // authentic
    // approximation: RAC3 sells it from Obani Gemini, its level 11. This is RAC2's.
    /* vendor_planet */ 11,                     // Joba
};

}  // namespace rac3::disc_blade
