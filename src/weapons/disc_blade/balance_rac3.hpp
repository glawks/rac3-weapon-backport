// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3 mode: the original game's values, as far as they are known.
#pragma once

#include "weapons/disc_blade/balance.hpp"

namespace rac3::disc_blade {

constexpr Balance kRac3Balance = {
    // published: 500, 600, 1400, 2400 and 3600, which are 20 times what the game counts in.
    /* damage */ {25.0f, 30.0f, 70.0f, 120.0f, 180.0f},
    /* max_ammo */ {25, 25, 25, 25, 25},        // from OpenRAC's save editor for RAC3
    /* starting_ammo */ 25,                     // approximation: full, as RAC3's other guns start
    // approximation: the Rift Inducer's, which RAC3 sells for nearly the same price.
    /* xp_points */ {800, 2400, 6400, 12400},
    // RAC2-adjusted: RAC2's kills are worth far less than RAC3's. The Rift Inducer's.
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 3,                         // approximation: an eighth of the cap
    /* price, ammo_price */ 175000, 10,         // published
    // approximation: RAC3 sells it from Obani Gemini, its level 11. This is RAC2's.
    /* vendor_planet */ 11,                     // Joba
};

}  // namespace rac3::disc_blade
