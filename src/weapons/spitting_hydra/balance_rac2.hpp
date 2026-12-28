// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2 mode, the default.
#pragma once

#include "weapons/spitting_hydra/balance.hpp"

namespace rac3::spitting_hydra {

constexpr Balance kRac2Balance = {
    // RAC2-adjusted: about a third of RAC3's, as the other weapons' are, and more at each level.
    /* damage */ {3.0f, 4.0f, 5.0f, 6.0f, 7.0f},
    /* last_bolt */ 1.0f,
    // The rest is as in RAC3 mode, and labelled there.
    /* max_ammo */ {15, 15, 15, 15, 15},
    /* starting_ammo */ 15,
    /* xp_points */ {300, 900, 1800, 3000},
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 2,
    // RAC2-adjusted: about two thirds of RAC3's price, as the other weapons' are.
    /* price, ammo_price */ 27000, 5,
    /* vendor_planet */ 4,                      // Barlow
};

}  // namespace rac3::spitting_hydra
