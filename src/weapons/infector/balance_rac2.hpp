// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2 mode, the default.
#pragma once

#include "weapons/infector/balance.hpp"

namespace rac3::infector {

constexpr Balance kRac2Balance = {
    // RAC2-adjusted: a third of RAC3's, as the Annihilator's, since RAC2's enemies have less health. The infection then
    // lasts about as long as there. Not tried in play.
    /* power */ {3.0f, 4.0f, 5.5f, 7.0f, 10.0f},
    /* weak, frail */ 0.7f, 0.35f,              // RAC2-adjusted, by the same third
    // The rest is as in RAC3 mode, and labelled there.
    /* bite */ 1.0f,
    /* max_ammo */ {15, 15, 18, 18, 20},
    /* starting_ammo */ 15,
    /* xp_points */ {400, 1200, 3200, 7000},
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 2,
    /* price, ammo_price */ 18000, 20,
    /* vendor_planet */ 0,
};

}  // namespace rac3::infector
