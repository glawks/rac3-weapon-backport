// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3 mode.
#pragma once

#include "weapons/agents_of_doom/balance.hpp"

namespace rac3::agents_of_doom {

constexpr Balance kRac3Balance = {
    // authentic: rows 87 to 91 of the weapon table, and agent_tick.
    /* damage */ {12.0f, 16.0f, 22.0f, 25.0f, 30.0f},
    /* bullet, rocket */ 0.03f, 0.25f,
    // authentic, from the same rows.
    /* max_ammo */ {6, 6, 8, 8, 8},
    /* starting_ammo */ 6,
    /* xp_points */ {400, 1400, 4400, 10400},   // 400, 1000, 3000 and 6000 for one level after the other
    // RAC2-adjusted: RAC2's kills are worth far less than RAC3's. The Rift Inducer's.
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 1,                         // authentic
    /* price, ammo_price */ 60000, 75,          // authentic
    /* vendor_planet */ 0,                      // approximation: where RAC3 sells it first was not found
};

}  // namespace rac3::agents_of_doom
