// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2 mode, the default.
#pragma once

#include "weapons/flux_rifle/balance.hpp"

namespace rac3::flux_rifle {

constexpr Balance kRac2Balance = {
    // RAC2-adjusted: a third of RAC3's for V1 to V3, as the Infector's and the Annihilator's, since RAC2's enemies have
    // less health. V4 and V5 grow on from there instead of RAC3's leap, which would leave nothing standing. With one
    // shot a second and ten rounds it stays above the mod's other guns. Not tried in play.
    /* damage */ {5.0f, 6.5f, 8.5f, 11.0f, 15.0f},
    // The rest is as in RAC3 mode, and labelled there.
    /* max_ammo */ {10, 12, 12, 12, 15},
    /* starting_ammo */ 10,
    /* xp_points */ {200, 800, 2300, 5200},
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 1,
    /* price, ammo_price */ 75000, 50,
    /* vendor_planet */ 0,
};

}  // namespace rac3::flux_rifle
