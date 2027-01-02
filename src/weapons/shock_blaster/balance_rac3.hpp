// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3 mode: the original game's values.
#pragma once

#include "weapons/shock_blaster/balance.hpp"

namespace rac3::shock_blaster {

constexpr Balance kRac3Balance = {
    // authentic, all from rows 39 to 43 of the weapon table.
    /* damage */ {2.0f, 2.5f, 3.0f, 4.0f, 5.0f},
    /* max_ammo */ {30, 35, 40, 40, 50},
    /* starting_ammo */ 30,
    /* xp_points */ {150, 550, 1250, 2250},     // 150, 400, 700 and 1000 for one level after the other
    // RAC2-adjusted: RAC2's kills are worth far less than RAC3's. The Rift Inducer's.
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 4,                         // authentic
    // approximation: RAC3 gives it away. The framework's vendor needs a price, so the least there is.
    /* price, ammo_price */ 1, 5,               // a round's is authentic
    /* vendor_planet */ 0,                      // every vendor, from the start, as RAC3 gives it at its start
};

}  // namespace rac3::shock_blaster
