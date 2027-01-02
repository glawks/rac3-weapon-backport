// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3 mode.
#pragma once

#include "weapons/qwack_o_ray/balance.hpp"

namespace rac3::qwack_o_ray {

constexpr Balance kRac3Balance = {
    /* damage */ {50.0f, 75.0f, 100.0f, 125.0f, 150.0f},  // authentic: rows 143 to 147 of the weapon table
    /* xp_points */ {1000, 4000, 12000, 28000},  // authentic: 1000, 3000, 8000 and 16000 for one level after the other
    // RAC2-adjusted: RAC2's kills are worth far less than RAC3's. The Rift Inducer's.
    /* xp_scale */ 10.0f,
    /* price */ 200000,                          // authentic
    /* vendor_planet */ 0,                       // approximation: where RAC3 sells it first was not found
};

}  // namespace rac3::qwack_o_ray
