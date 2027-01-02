// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2 mode, the default.
#pragma once

#include "weapons/shock_blaster/balance.hpp"

namespace rac3::shock_blaster {

constexpr Balance kRac2Balance = {
    // RAC2-adjusted: a little above RAC3's. RAC2's own shotgun, the Blitz Gun, does 3, and 6 upgraded. A charged
    // shot does three times this and V5's beam ten times.
    /* damage */ {3.0f, 4.0f, 5.0f, 6.0f, 8.0f},
    // The rest is as in RAC3 mode, and labelled there.
    /* max_ammo */ {30, 35, 40, 40, 50},
    /* starting_ammo */ 30,
    /* xp_points */ {150, 550, 1250, 2250},
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 4,
    // RAC2-adjusted: a little less than the Blitz Gun's 15,000, as this one is there from the start.
    /* price, ammo_price */ 10000, 5,
    /* vendor_planet */ 0,
};

}  // namespace rac3::shock_blaster
