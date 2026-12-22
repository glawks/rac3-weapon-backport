// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3 mode: the original game's values.
#pragma once

#include "weapons/ry3no/balance.hpp"

namespace rac3::ry3no {

constexpr Balance kRac3Balance = {
    /* max_ammo */ {25, 30, 35, 40, 50},                 // authentic, +0x8A
    /* starting_ammo */ 25,                              // authentic, +0x8E
    /* xp_points */ {20000, 50000, 90000, 140000},       // authentic, +0x68
    // authentic: 1 / +0x50, times 1.3 from V2 on (ryno_update)
    /* seconds_between_shots */ {1.0f, 1.3f, 1.3f, 1.3f, 1.3f},
    /* damage */ {300.0f, 350.0f, 400.0f, 450.0f, 500.0f},  // authentic, +0x6C
    /* first_splash */ 30.0f,                            // authentic, +0x70
    // approximation: RAC3's crates give none (+0x88 is 0), but the framework has no way to leave a
    // weapon out of its crate drops, and reads 0 as an eighth of the cap. 1 is its least.
    /* crate_ammo */ 1,
};

}  // namespace rac3::ry3no
