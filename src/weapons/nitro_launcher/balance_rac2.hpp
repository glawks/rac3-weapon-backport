// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2 mode, the default.
#pragma once

#include "weapons/nitro_launcher/balance.hpp"

namespace rac3::nitro_launcher {

constexpr Balance kRac2Balance = {
    // RAC2-adjusted: a third of RAC3's, as the mod's other weapons have it.
    /* damage */ {3.0f, 4.0f, 5.0f, 7.0f, 13.0f},
    /* fragment */ 3.0f,
    // The rest is as in RAC3 mode, and labelled there.
    /* max_ammo */ {8, 8, 10, 10, 12},
    /* starting_ammo */ 8,
    /* xp_points */ {200, 500, 1100, 2600},
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 1,
    // RAC2-adjusted: RAC3 gives it away.
    /* price, ammo_price */ 7500, 50,
    /* vendor_planet */ 0,                      // every vendor, from the start
};

}  // namespace rac3::nitro_launcher
