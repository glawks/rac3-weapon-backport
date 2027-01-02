// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3 mode.
#pragma once

#include "weapons/infector/balance.hpp"

namespace rac3::infector {

constexpr Balance kRac3Balance = {
    // authentic: rows 55 to 59 of the weapon table, infector_blob_update and enemy_infection_update.
    /* power */ {9.0f, 12.0f, 16.0f, 20.0f, 30.0f},
    /* weak, frail */ 2.0f, 1.0f,
    // approximation: RAC3's infected enemies do each other what they do the hero. RAC2's do so here, with RAC2's numbers.
    /* bite */ 1.0f,
    // authentic, from the same rows.
    /* max_ammo */ {15, 15, 18, 18, 20},
    /* starting_ammo */ 15,
    /* xp_points */ {400, 1200, 3200, 7000},    // 400, 800, 2000 and 3800 for one level after the other
    // RAC2-adjusted: RAC2's kills are worth far less than RAC3's. The Rift Inducer's.
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 2,                         // authentic
    /* price, ammo_price */ 18000, 20,          // authentic
    /* vendor_planet */ 0,                      // approximation: where RAC3 sells it first was not found
};

}  // namespace rac3::infector
