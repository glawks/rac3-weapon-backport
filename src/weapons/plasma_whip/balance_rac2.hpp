// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2 mode, the default.
#pragma once

#include "weapons/plasma_whip/balance.hpp"

namespace rac3::plasma_whip {

constexpr Balance kRac2Balance = {
    // RAC2-adjusted: one and a half times RAC3's, rounded, as the Shock Blaster's, the other weapon here that has to be
    // used from close by. Not tried in play.
    /* damage */ {3.0f, 4.0f, 5.5f, 7.5f, 10.0f},
    // The rest is as in RAC3 mode, and labelled there.
    /* max_ammo */ {25, 30, 35, 40, 50},
    /* starting_ammo */ 25,
    /* xp_points */ {200, 1000, 2800, 6100},
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 3,
    /* price, ammo_price */ 7500, 3,
    /* vendor_planet */ 0,
};

}  // namespace rac3::plasma_whip
