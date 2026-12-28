// SPDX-License-Identifier: GPL-3.0-or-later
// The pictures the Rift Inducer's effects are made of: RAC3's own by number, and plain ones of this mod's
// for players without RAC3. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "shared/effect_picture.hpp"

namespace rac3::rift_inducer {

enum class Art { Glow, Beam, Star, Ring, Core, Flame, Halo, DiscMask, Disc, Swirl, Spiral, LensMask, Count };
constexpr std::size_t kArts = static_cast<std::size_t>(Art::Count);

// Which of RAC3's effect pictures each is.
constexpr std::array<int, kArts> kArtNumbers = {11, 18, 49, 54, 57, 63, 65, 71, 72, 75, 76, 77};

// This mod's own, drawn here: nothing in them is RAC3's.
std::vector<EffectPicture> own_pictures();

}  // namespace rac3::rift_inducer
