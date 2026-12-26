// SPDX-License-Identifier: GPL-3.0-or-later
// The pictures the charges, blasts and clouds are drawn with. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "shared/effect_picture.hpp"

namespace rac3::nitro_launcher {

enum class Art {
    Halo, FireCore, FireGlow, Fan, CloudCore, Band, GatherBand, Bolt, Spark, Ring, Glow, Flash, OuterBand, DiscMask, Disc,
    SwirlFirst, SwirlSecond, SwirlThird, SwirlFourth, LensMask, MarkSecond, MarkFirst, Streak, SmokeRay, SlowRay, Count
};
constexpr std::size_t kArts = static_cast<std::size_t>(Art::Count);

// Which of RAC3's effect pictures each is. From kFirstParticle on: which of its particles' pictures.
constexpr std::array<int, kArts> kArtNumbers = {11, 14, 16, 23, 26, 29, 42, 43, 47, 54, 57, 61, 63, 71, 72,
                                                73, 74, 75, 76, 77, 87, 88, 12, 25, 60};
constexpr std::size_t kFirstParticle = static_cast<std::size_t>(Art::Streak);

// This mod's own, drawn here: nothing in them is RAC3's.
std::vector<EffectPicture> own_pictures();
// The shadow under a charge, whichever pictures are used: RAC3's is not among those of its effects.
EffectPicture shadow_picture();

}  // namespace rac3::nitro_launcher
