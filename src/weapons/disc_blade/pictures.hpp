// SPDX-License-Identifier: GPL-3.0-or-later
// The pictures the discs' effects are made of: RAC3's own by number, and plain ones of this mod's for players
// without RAC3. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "shared/effect_picture.hpp"

namespace rac3::disc_blade {

// The ribbons are V2's, V3's, and V4's and V5's.
enum class Art { Ribbon, LaterRibbon, Core, Star, Glow, LastRibbon, Count };
constexpr std::size_t kArts = static_cast<std::size_t>(Art::Count);

// Which of RAC3's effect pictures each is.
constexpr std::array<int, kArts> kArtNumbers = {8, 29, 47, 49, 57, 60};

// This mod's own, drawn here: nothing in them is RAC3's.
std::vector<EffectPicture> own_pictures();

}  // namespace rac3::disc_blade
