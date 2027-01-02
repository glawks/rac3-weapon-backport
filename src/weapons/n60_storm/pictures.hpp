// SPDX-License-Identifier: GPL-3.0-or-later
// The pictures its shots are drawn with. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "shared/effect_picture.hpp"

namespace rac3::n60_storm {

enum class Art {
    Cross, Star, Core, Halo, Streak, Tail, Burst, Band,       // effects
    Fire, Glint, Trail1, Trail2, Pop0, Pop1, Pop2, Pop4, Lamp,         // particles. The Pops are entries of RAC3's list for 0x5C
    Count
};
constexpr std::size_t kArts = static_cast<std::size_t>(Art::Count);

// Which of RAC3's effect pictures each is. From kFirstParticle on: which of its particles' pictures.
constexpr std::array<int, kArts> kArtNumbers = {57, 49, 47, 11, 63, 14, 65, 43, 12, 21, 43, 44, 33, 34, 35, 36, 24};
constexpr std::size_t kFirstParticle = static_cast<std::size_t>(Art::Fire);

// This mod's own, drawn here: nothing in them is RAC3's.
std::vector<EffectPicture> own_pictures();

}  // namespace rac3::n60_storm
