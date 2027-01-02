// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3 mode.
#pragma once

#include "weapons/suck_cannon/balance.hpp"

namespace rac3::suck_cannon {

constexpr Balance kRac3Balance = {
    // authentic: rows 135 to 139 of the weapon table, and suck_cannon_update.
    /* damage */ {10.0f, 13.0f, 16.0f, 22.0f, 30.0f},
    /* capacity */ {10, 12, 15, 20, 20},
    // approximation: RAC3 marks each kind of enemy it may take, all of them small ones. RAC2's have no such mark. 10 of the
    // 15 kinds whose health is known have no more than 12 (docs/rift_inducer/RIFT_INDUCER_DRAW_ORDER.md).
    /* small_health, small_radius */ 12.0f, 2.5f,
    /* xp_points */ {200, 800, 2000, 4000},     // authentic: 200, 600, 1200 and 2000 for one level after the other
    // RAC2-adjusted: RAC2's kills are worth far less than RAC3's. The Rift Inducer's.
    /* xp_scale */ 10.0f,
    /* price */ 8000,                           // authentic
    /* vendor_planet */ 0,                      // approximation: where RAC3 sells it first was not found
};

}  // namespace rac3::suck_cannon
