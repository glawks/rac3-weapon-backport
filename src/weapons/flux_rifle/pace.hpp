// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3's numbers for its two kinds of disc: 60 ticks a second, and PAL's 50.
#pragma once

namespace rac3::flux_rifle {

struct Pace {
    bool pal = false;

    int ticks(int of_60) const { return pal ? (of_60 * 5 + 2) / 6 : of_60; }
    float a_tick(float a_second) const { return a_second / (pal ? 50.0f : 60.0f); }
};

}  // namespace rac3::flux_rifle
