// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3 mode: the original game's values.
#pragma once

#include "weapons/annihilator/balance.hpp"

namespace rac3::annihilator {

constexpr Balance kRac3Balance = {
    // authentic, all from rows 63 to 67 of the weapon table.
    /* damage */ {25.0f, 30.0f, 40.0f, 55.0f, 70.0f},
    /* blast */ 6.0f,
    /* max_ammo */ {20, 20, 22, 22, 25},
    /* starting_ammo */ 20,
    /* xp_points */ {800, 2400, 6400, 12400},
    // RAC2-adjusted: RAC2's kills are worth far less than RAC3's. As for the mod's other weapons.
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 2,                         // authentic
    /* price, ammo_price */ 150000, 20,         // authentic
    // approximation: RAC3 sells it from Tyhrranosis, its level 9. This is RAC2's.
    /* vendor_planet */ 9,                      // Dobbo
};

}  // namespace rac3::annihilator
