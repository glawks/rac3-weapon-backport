// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2 mode, the default.
#pragma once

#include "weapons/agents_of_doom/balance.hpp"

namespace rac3::agents_of_doom {

constexpr Balance kRac2Balance = {
    // RAC2-adjusted: a third of RAC3's, as the Annihilator's, since RAC2's enemies have less health. Not tried in play.
    /* damage */ {4.0f, 5.5f, 7.5f, 8.5f, 10.0f},
    // RAC2-adjusted: as in RAC3 mode, of the smaller damage.
    /* bullet, rocket */ 0.03f, 0.25f,
    // The rest is as in RAC3 mode, and labelled there.
    /* max_ammo */ {6, 6, 8, 8, 8},
    /* starting_ammo */ 6,
    /* xp_points */ {400, 1400, 4400, 10400},
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 1,
    /* price, ammo_price */ 60000, 75,
    /* vendor_planet */ 0,
};

}  // namespace rac3::agents_of_doom
