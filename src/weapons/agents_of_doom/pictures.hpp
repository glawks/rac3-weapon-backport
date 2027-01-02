// SPDX-License-Identifier: GPL-3.0-or-later
// The pictures its effects are drawn with. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "shared/effect_picture.hpp"

namespace rac3::agents_of_doom {

enum class Art {
    MarkFirst, MarkSecond,                          // effects: the landing mark
    Glow, Ball, Spike, Tracer, Missile, Band,       // and what glows
    Ring, Column, Fire,                             // the Dread blast's
    Smoke, Spark, Ember, Star1, Star2, Star3, Star4,  // particles
    Shadow,                                         // this mod's own, always
    Count
};
constexpr std::size_t kArts = static_cast<std::size_t>(Art::Count);

// Which of RAC3's effect pictures each is. From kFirstParticle on: which of its particles' pictures. The ones from
// kFirstOwn on are not RAC3's.
constexpr std::array<int, kArts> kArtNumbers = {17, 18, 11, 57, 47, 63, 44, 23, 43, 50, 46, 0, 14, 18, 53, 54, 55, 56, -1};
constexpr std::size_t kFirstParticle = static_cast<std::size_t>(Art::Smoke);
constexpr std::size_t kFirstOwn = static_cast<std::size_t>(Art::Shadow);

// This mod's own, drawn here: nothing in them is RAC3's.
std::vector<EffectPicture> own_pictures();

}  // namespace rac3::agents_of_doom
