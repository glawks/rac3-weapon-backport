// SPDX-License-Identifier: GPL-3.0-or-later
// The pictures the Holo Shield Glove's effects are made of.
#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "shared/effect_picture.hpp"

namespace rac3::holo_shield {

enum class Art {
    MarkFirst, MarkSecond,                                       // effects: the landing mark
    Disc, Edge, Glow, Ring, Rays, Band, Heart, Jag, Star, Fire,  // and what glows
    Swirl, Hoop,                                                 // V1's and V2's middle
    Beam, Core,                                                  // V5's pulse
    Puff, Spark, Ember, Twinkle,                                 // particles
    FirstWall,                                                   // the wall of V1 and V2, then that from V3 on: see walls()
    Count = FirstWall + 18
};
constexpr std::size_t kArts = static_cast<std::size_t>(Art::Count);

// Which of RAC3's effect pictures each is. From kFirstParticle on: which of its particles' pictures.
constexpr std::array<int, static_cast<std::size_t>(Art::FirstWall)> kArtNumbers = {88, 87, 5, 8, 11, 27, 42, 43, 44, 47, 49, 57, 75, 76, 62, 63, 0, 14, 18, 23};
constexpr std::size_t kFirstParticle = static_cast<std::size_t>(Art::Puff);
constexpr std::size_t kFirstWall = static_cast<std::size_t>(Art::FirstWall);

// A wall's light is two pictures multiplied, the second one turning on the first (holo_masked_strip). That takes the
// console two passes RAC2's own routine cannot do, so they are multiplied here: for each of this many turns, to fade from
// one to the next.
struct WallKind {
    std::size_t first, turns;  // the first one's place after FirstWall
    float zoom;                // of the second picture
};
constexpr WallKind kOldWall = {0, 6, 1.7f}, kNewWall = {6, 12, 1.0f};
constexpr int kOldMask = 71, kOldLight = 72, kNewBoth = 67;  // RAC3's numbers of them

// All of both, from those pictures.
std::vector<EffectPicture> walls(const EffectPicture& old_mask, const EffectPicture& old_light, const EffectPicture& new_both);

// This mod's own, drawn here: nothing in them is RAC3's.
std::vector<EffectPicture> own_pictures();

}  // namespace rac3::holo_shield
