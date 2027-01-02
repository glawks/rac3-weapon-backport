// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2 mode, the default.
#pragma once

#include "weapons/holo_shield/balance.hpp"

namespace rac3::holo_shield {

constexpr Balance kRac2Balance = {
    // RAC2-adjusted: a third of RAC3's, as the Annihilator's, since RAC2's enemies have less health. Not tried in play.
    /* damage */ {3.5f, 5.0f, 6.5f, 8.5f, 10.0f},
    /* pulse */ 0.25f,    // as in RAC3 mode, of the smaller damage
    /* landing */ 1.5f,   // RAC2-adjusted: a third
    /* drain */ 0.35f,    // RAC2-adjusted: a third
    // The rest is as in RAC3 mode, and labelled there.
    /* hits */ 4,
    /* max_ammo */ {8, 8, 10, 10, 12},
    /* starting_ammo */ 8,
    /* xp_points */ {150, 600, 1950, 4650},
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 1,
    /* price, ammo_price */ 30000, 20,
    /* vendor_planet */ 0,
};

}  // namespace rac3::holo_shield
