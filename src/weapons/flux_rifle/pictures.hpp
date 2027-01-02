// SPDX-License-Identifier: GPL-3.0-or-later
// The pictures its shots and its scope are drawn with. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "shared/effect_picture.hpp"

namespace rac3::flux_rifle {

enum class Art {
    Soft, Wave, Tube, Lava, Bolt, Star,        // effects
    Spark1, Spark2, Spark3, Glint, Ray, Burst,  // particles
    Count
};
constexpr std::size_t kArts = static_cast<std::size_t>(Art::Count);

// Which of RAC3's effect pictures each is. From kFirstParticle on: which of its particles' pictures.
constexpr std::array<int, kArts> kArtNumbers = {14, 23, 21, 10, 54, 9, 20, 27, 29, 21, 25, 35};
constexpr std::size_t kFirstParticle = static_cast<std::size_t>(Art::Spark1);

// What lies over the level while he looks through the scope: effects too, but drawn flat on the screen. Of the first
// there is a quarter, its top left.
enum class Lens { Scope, Mark, Count };
constexpr std::size_t kLenses = static_cast<std::size_t>(Lens::Count);
constexpr std::array<int, kLenses> kLensNumbers = {70, 32};

// This mod's own, drawn here: nothing in them is RAC3's.
std::vector<EffectPicture> own_pictures();
std::vector<EffectPicture> own_lenses();

}  // namespace rac3::flux_rifle
