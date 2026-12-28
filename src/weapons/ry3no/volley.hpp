// SPDX-License-Identifier: GPL-3.0-or-later
// A volley at each level, the same in both balance modes. Every value is authentic, read from
// RAC3's code and data, except where a comment says otherwise.
#pragma once

#include <array>
#include <cstddef>

#include "shared/missiles.hpp"
#include "shared/targeting.hpp"
#include "weapons/ry3no/balance.hpp"

namespace rac3::ry3no {

// In the gun's own axes: the RY3NO's muzzle (ntsc D_L01_001DDD20). The same as the RYNO II's.
constexpr Vec kMuzzle = {0.513f, -1.0f, 0.183f};

// ryno_update: 45 degrees at the gun, 25 at 48 units.
constexpr Cone kCone = {48.0f, 0.78539819f, 0.43633232f};

struct Volley {
    int missiles;           // and the most targets
    float reach;            // of a missile's splash. From V2 on only to enemies: see Warhead::blast
    float blast;
    MissileKind kind;
};

// func_L01_00383FB8: shot speed 50, 250 ticks at 50 a second.
constexpr MissileKind kFirstMissile = {
    /* speed */ 50.0f, /* turn */ 4.0f, 10.0f, /* spin */ 360.0f, 600.0f,
    /* delay_max */ 0.0f, /* life */ 5.0f, /* range */ 60.0f,
};
// func_L01_003DCAA0: slower, and each leaves up to 30 ticks of 60 later.
constexpr MissileKind kLaterMissile = {
    /* speed */ 40.0f, /* turn */ 4.0f, 10.0f, /* spin */ 360.0f, 600.0f,
    /* delay_max */ 0.5f, /* life */ 5.0f, /* range */ 60.0f,
};

// The same at V5, but wide spirals, pulled to the rally point, and 2 seconds of flight.
constexpr MissileKind kGatheringMissile = {
    /* speed */ 40.0f, /* turn */ 50.0f, 70.0f, /* spin */ 360.0f, 600.0f,
    /* delay_max */ 0.5f, /* life */ 2.0f, /* range */ 60.0f,
};

constexpr std::array<Volley, kLevels> kVolleys = {{
    {8, 4.0f, 0.0f, kFirstMissile},
    {16, 4.0f, 1.25f, kLaterMissile},
    {16, 4.0f, 1.25f, kLaterMissile},
    {16, 4.0f, 1.25f, kLaterMissile},
    // The RYNOCIRATOR: no targets and no marks. The strike at the rally point follows (rynocirator.hpp).
    {16, 1.0f, 1.25f, kGatheringMissile},
}};

}  // namespace rac3::ry3no
