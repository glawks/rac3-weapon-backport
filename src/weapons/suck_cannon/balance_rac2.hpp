// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2 mode, the default.
#pragma once

#include "weapons/suck_cannon/balance.hpp"

namespace rac3::suck_cannon {

constexpr Balance kRac2Balance = {
    // RAC2-adjusted: a third of RAC3's, as the Infector's and the Annihilator's, since RAC2's enemies have less health.
    // Not tried in play.
    /* damage */ {3.5f, 4.5f, 5.5f, 7.5f, 10.0f},
    // The rest is as in RAC3 mode, and labelled there.
    /* capacity */ {10, 12, 15, 20, 20},
    /* small_health, small_radius */ 12.0f, 2.5f,
    /* xp_points */ {200, 800, 2000, 4000},
    /* xp_scale */ 10.0f,
    /* price */ 8000,
    /* vendor_planet */ 0,
};

}  // namespace rac3::suck_cannon
