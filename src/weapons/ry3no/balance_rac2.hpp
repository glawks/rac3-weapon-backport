// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2 mode, the default.
#pragma once

#include "weapons/ry3no/balance.hpp"

namespace rac3::ry3no {

constexpr Balance kRac2Balance = {
    /* max_ammo */ {25, 30, 35, 40, 50},                      // RAC3's own
    /* starting_ammo */ 25,
    // RAC2-adjusted: a tenth of RAC3's, in the same proportions. The framework's test logs show
    // RAC2 kills worth 48 to 143 units (1.5 to 4.5 points), which would make RAC3's 20,000 points
    // to V2 several thousand kills.
    /* xp_points */ {2000, 5000, 9000, 14000},
    // RAC2-adjusted: with the thresholds above, the same pace as RAC3 mode. The owner's choice.
    /* xp_scale */ 10.0f,
    /* seconds_between_shots */ {1.0f, 1.3f, 1.3f, 1.3f, 1.3f},  // RAC3's own
    // RAC2-adjusted: a third of RAC3's, so that a V1 missile does the 100 of RAC2's own RYNO II (read
    // from the game's weapon table) and the levels grow in RAC3's proportions.
    /* damage */ {100.0f, 117.0f, 133.0f, 150.0f, 167.0f},
    /* first_splash */ 10.0f,
    // RAC2-adjusted: the framework's least, since one round is a whole volley.
    /* crate_ammo */ 1,
    // RAC2-adjusted: what the RYNO II costs, eight of its 50 bolt rockets, and the planet that sells it.
    /* price, ammo_price */ 1000000, 400,
    /* vendor_planet */ 4,  // Barlow
};

}  // namespace rac3::ry3no
