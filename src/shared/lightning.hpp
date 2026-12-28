// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3's lightning, moby class 0x1195 (func_L01_0034E558, func_L01_0034E808 and func_L01_0034EAA0, NTSC-U
// func_L01_0034DAA0 and func_L01_0034DFD0): its two lines and the sparkles where it ends. Who it strikes is the
// weapon's own. No engine calls here: lightning_art.hpp draws it.
#pragma once

#include <array>
#include <cstdint>
#include <functional>

#include "shared/particles.hpp"
#include "shared/random.hpp"
#include "shared/vec.hpp"

namespace rac3 {

// The numbers of RAC3's lightning.
struct BoltShape {
    int life = 0;  // ticks
    float noise_min = 0.0f, noise_max = 0.0f;
    float bow = 0.0f, bow_turn = 0.0f;                    // the first line; the turn in degrees a tick
    float wave = 0.0f, wave_side = 0.0f, wave_back = 0.0f, wave_step = 0.0f;  // the second
    float swell_turn = 0.0f, swell_step = 0.0f;           // how the second line's height changes
};
// NTSC-U 0x1DD450 to 0x1DD474 and 0x1DD48C. PAL's are not read: only its life is known to be shorter, as
// func_L01_0034E558 works it out.
constexpr BoltShape bolt_shape(bool pal) {
    return {pal ? 12 : 15, 0.0f, 0.2f, 0.1f, 10.0f, 0.75f, 0.5f, 0.802851439f, 0.994837642f, 0.0523599982f, 0.209439993f};
}

struct Lightning {
    Vec from, to;
    std::uint32_t colour = 0;    // 0xBBGGRR
    int life = 0, wait = 0;      // ticks: until it is over, and until it hits
    float bow = 0.0f, wave = 0.0f, swell = 0.0f;  // angles
    // Its two lines, x along the way from `from` to `to`. RAC3 never sets the second one's last point.
    std::array<Vec, 10> first{};
    std::array<Vec, 20> second{};
};

// Lays out its lines for this tick. It gets to its end as it hits, `strike` ticks after its start.
void reach_out(Lightning& b, const BoltShape& shape, int strike, Random& random);

// Its sparkles at its end, for each tick from its hit on.
void burst(const Lightning& b, Random& random, const std::function<void(const Glint&)>& spark);

}  // namespace rac3
