// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2 mode, the default. Provisional: nothing here has been tuned by play yet (Stage 6).
#pragma once

#include "weapons/ry3no/balance.hpp"

namespace rac3::ry3no {

constexpr Balance kRac2Balance = {
    // RAC3's own caps: with no damage tuned yet there is no reason to change them.
    /* max_ammo */ {25, 30, 35, 40, 50},
    /* starting_ammo */ 25,
    // RAC2-adjusted: a tenth of RAC3's, in the same proportions. The framework's test logs show
    // RAC2 kills worth 48 to 143 units (1.5 to 4.5 points), which would make RAC3's 20,000 points
    // to V2 several thousand kills.
    /* xp_points */ {2000, 5000, 9000, 14000},
    /* seconds_between_shots */ {1.0f, 1.3f, 1.3f, 1.3f, 1.3f},  // RAC3's own
    // Not adjusted yet: RAC3's own, until they have been tried on RAC2's enemies (Stage 6).
    /* damage */ {300.0f, 350.0f, 400.0f, 450.0f, 500.0f},
    /* first_splash */ 30.0f,
    // RAC2-adjusted: the framework's least, since one round is a whole volley.
    /* crate_ammo */ 1,
};

}  // namespace rac3::ry3no
