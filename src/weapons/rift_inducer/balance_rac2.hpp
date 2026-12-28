// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2 mode, the default.
#pragma once

#include "weapons/rift_inducer/balance.hpp"

namespace rac3::rift_inducer {

constexpr Balance kRac2Balance = {
    // RAC2-adjusted: a third of RAC3's, as the RY3NO's is, which makes a RY3NO missile do what RAC2's own
    // RYNO II does. The health of RAC2's enemies is not known yet: the mod logs it (see Play::note).
    /* damage */ {17.0f, 22.0f, 25.0f, 28.0f, 33.0f},
    /* max_ammo */ {8, 8, 10, 10, 12},          // RAC3's own
    /* starting_ammo */ 8,                      // RAC3's own
    /* xp_points */ {800, 2400, 6400, 12400},   // RAC3's own
    // RAC2-adjusted: what a kill counts for the RY3NO in this mode, the pace the owner chose. With the 62
    // units (1.9 points) a RAC2 kill gave in the owner's log, V2 takes about 41 kills and V5 about 640.
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 1,                         // RAC3's own
    // RAC2-adjusted: two thirds of RAC3's price, as RAC2's Bouncer is of RAC3's. RAC2 asks as much for its
    // Hoverbomb Gun, another slow shot for groups, and this is the planet that sells that. RAC3's own
    // price a round: the Bouncer and the Plasma Coil cost the same a round in both games.
    /* price, ammo_price */ 120000, 100,
    /* vendor_planet */ 12,                     // Todano
};

}  // namespace rac3::rift_inducer
