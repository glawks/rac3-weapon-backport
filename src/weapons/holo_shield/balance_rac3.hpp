// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3 mode.
#pragma once

#include "weapons/holo_shield/balance.hpp"

namespace rac3::holo_shield {

constexpr Balance kRac3Balance = {
    // authentic: rows 103 to 107 of the weapon table, and holo_shield_update and holo_drain_update.
    /* damage */ {10.0f, 15.0f, 20.0f, 25.0f, 30.0f},
    /* pulse */ 0.25f,
    /* landing */ 5.0f,
    /* drain */ 1.0f,
    // authentic: what holo_shield_spawn falls back to, as the number it works them out from is 0 on both discs.
    /* hits */ 4,
    // authentic, from the same rows.
    /* max_ammo */ {8, 8, 10, 10, 12},
    /* starting_ammo */ 8,
    /* xp_points */ {150, 600, 1950, 4650},     // 150, 450, 1350 and 2700 for one level after the other
    // RAC2-adjusted: RAC2's kills are worth far less than RAC3's. The Rift Inducer's.
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 1,                         // authentic
    /* price, ammo_price */ 30000, 20,          // authentic
    /* vendor_planet */ 0,                      // approximation: where RAC3 sells it first was not found
};

}  // namespace rac3::holo_shield
