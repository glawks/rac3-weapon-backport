// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2 mode, the default.
#pragma once

#include "weapons/qwack_o_ray/balance.hpp"

namespace rac3::qwack_o_ray {

constexpr Balance kRac2Balance = {
    // RAC2-adjusted: a third of RAC3's, as the other weapons', since RAC2's enemies have less health. Not tried in play.
    /* damage */ {16.5f, 25.0f, 33.0f, 41.5f, 50.0f},
    // The rest is as in RAC3 mode, and labelled there.
    /* xp_points */ {1000, 4000, 12000, 28000},
    /* xp_scale */ 10.0f,
    /* price */ 200000,
    /* vendor_planet */ 0,
};

}  // namespace rac3::qwack_o_ray
