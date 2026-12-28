// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2 mode, the default.
#pragma once

#include "weapons/disc_blade/balance.hpp"

namespace rac3::disc_blade {

constexpr Balance kRac2Balance = {
    // RAC2-adjusted: a third of RAC3's, as the RY3NO's and the Rift Inducer's are.
    /* damage */ {8.0f, 10.0f, 12.0f, 13.0f, 15.0f},
    // The rest is as in RAC3 mode, and labelled there.
    /* max_ammo */ {25, 25, 25, 25, 25},
    /* starting_ammo */ 25,
    /* xp_points */ {700, 2100, 6100, 12100},
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 2,
    // RAC2-adjusted: about two thirds of RAC3's price, as the Rift Inducer's is.
    /* price, ammo_price */ 115000, 10,
    /* vendor_planet */ 11,                     // Joba
};

}  // namespace rac3::disc_blade
