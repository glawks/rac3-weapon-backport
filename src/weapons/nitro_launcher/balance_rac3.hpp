// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3 mode: the original game's values.
#pragma once

#include "weapons/nitro_launcher/balance.hpp"

namespace rac3::nitro_launcher {

constexpr Balance kRac3Balance = {
    // authentic: rows 119 to 123 of the weapon table, and enemy_bullet_spawn's 10.
    /* damage */ {10.0f, 12.0f, 15.0f, 20.0f, 40.0f},
    /* fragment */ 10.0f,
    /* max_ammo */ {8, 8, 10, 10, 12},
    /* starting_ammo */ 8,
    /* xp_points */ {200, 500, 1100, 2600},
    // RAC2-adjusted: RAC2's kills are worth far less than RAC3's. As for the mod's other weapons.
    /* xp_scale */ 10.0f,
    /* crate_ammo */ 1,                         // authentic
    // approximation: RAC3 has no price, as he starts with it (0 in the table). The framework has no way to give a
    // weapon away, and takes 0 for one that is not sold, so it costs next to nothing.
    /* price, ammo_price */ 1, 50,              // the round's is authentic
    // As he has it from the start of RAC3.
    /* vendor_planet */ 0,                      // every vendor, from the start
};

}  // namespace rac3::nitro_launcher
