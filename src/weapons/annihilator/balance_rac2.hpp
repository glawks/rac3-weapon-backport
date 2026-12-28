// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2 mode, the default.
#pragma once

#include "weapons/annihilator/balance.hpp"

namespace rac3::annihilator {

constexpr Balance kRac2Balance = {
    // RAC2-adjusted: a third of RAC3's, as the mod's other weapons have it.
    /* damage */ {8.0f, 10.0f, 13.0f, 18.0f, 23.0f},
    /* blast */ 2.0f,
    // The rest is as in RAC3 mode, and labelled there.
    /* max_ammo */ {20, 20, 22, 22, 25},
    /* starting_ammo */ 20,
    /* xp_points */ {800, 2400, 6400, 12400},
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 2,
    // RAC2-adjusted: two thirds of RAC3's price, as the mod's other weapons have it.
    /* price, ammo_price */ 100000, 20,
    /* vendor_planet */ 9,                      // Dobbo
};

}  // namespace rac3::annihilator
