// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2 mode, the default.
#pragma once

#include "weapons/n60_storm/balance.hpp"

namespace rac3::n60_storm {

constexpr Balance kRac2Balance = {
    // RAC2-adjusted: a little under one and a half times RAC3's, as RAC2's own shotgun (3) is to RAC3's (2). Not tried
    // in play. The Lancer's first bolt does 0.52 and comes far more often.
    /* damage */ {2.0f, 2.5f, 3.0f, 3.5f, 5.0f},
    // The rest is as in RAC3 mode, and labelled there.
    /* max_ammo */ {150, 175, 200, 225, 300},
    /* starting_ammo */ 150,
    /* xp_points */ {200, 700, 2200, 5500},
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 15,
    /* price, ammo_price */ 15000, 2,
    /* vendor_planet */ 0,
};

}  // namespace rac3::n60_storm
