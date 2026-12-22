// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3 mode: the original game's values.
#pragma once

#include "weapons/ry3no/balance.hpp"

namespace rac3::ry3no {

constexpr Balance kRac3Balance = {
    /* max_ammo */ {25, 30, 35, 40, 50},                 // authentic, +0x8A
    /* starting_ammo */ 25,                              // authentic, +0x8E
    /* xp_points */ {20000, 50000, 90000, 140000},       // authentic, +0x68
    // RAC2-adjusted: a RAC2 kill was worth 62 units (1.9 points) in the owner's log, which made V2 about
    // 10,000 kills away. This makes it about 100, and V5 about 720. It is also the framework's most.
    /* xp_scale */ 100.0f,
    // authentic: 1 / +0x50, times 1.3 from V2 on (ryno_update)
    /* seconds_between_shots */ {1.0f, 1.3f, 1.3f, 1.3f, 1.3f},
    /* damage */ {300.0f, 350.0f, 400.0f, 450.0f, 500.0f},  // authentic, +0x6C
    /* first_splash */ 30.0f,                            // authentic, +0x70
    // approximation: RAC3's crates give none (+0x88 is 0), but the framework has no way to leave a
    // weapon out of its crate drops, and reads 0 as an eighth of the cap. 1 is its least.
    /* crate_ammo */ 1,
    /* price, ammo_price */ 3000000, 1000,               // authentic, +0x7C and +0x84
    // approximation: RAC3 sells it in challenge mode only, which the framework cannot ask for. This is
    // RAC2's last planet.
    /* vendor_planet */ 20,                              // Yeedil
};

}  // namespace rac3::ry3no
