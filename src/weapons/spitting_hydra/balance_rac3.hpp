// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3 mode: the original game's values.
#pragma once

#include "weapons/spitting_hydra/balance.hpp"

namespace rac3::spitting_hydra {

constexpr Balance kRac3Balance = {
    // authentic, all from rows 71 to 75 of the weapon table.
    /* damage */ {10.0f, 12.0f, 14.0f, 16.0f, 20.0f},
    /* last_bolt */ 3.0f,                       // authentic, row 22: the lightning's own
    /* max_ammo */ {15, 15, 15, 15, 15},
    /* starting_ammo */ 15,
    /* xp_points */ {300, 900, 1800, 3000},
    // RAC2-adjusted: RAC2's kills are worth far less than RAC3's. The Rift Inducer's.
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 2,                         // authentic
    /* price, ammo_price */ 40000, 5,           // authentic
    // approximation: where RAC3 starts to sell it is not read. Chosen by its price.
    /* vendor_planet */ 4,                      // Barlow
};

}  // namespace rac3::spitting_hydra
