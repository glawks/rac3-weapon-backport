// SPDX-License-Identifier: GPL-3.0-or-later
// The pictures its effects are drawn with. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "shared/effect_picture.hpp"

namespace rac3::qwack_o_ray {

enum class Art {
    Tube, Ribbon, Core, Pulse, Glow, Star, Feather1, Feather2,  // effects
    Sparkle, Spark, Fire, Puff, Smoke, Scrap,                   // particles
    Shadow,                                                     // this mod's in any case
    Count
};
constexpr std::size_t kArts = static_cast<std::size_t>(Art::Count);

// Which of RAC3's effect pictures each is. From kFirstParticle on: which of its particles' pictures.
constexpr std::size_t kFirstParticle = static_cast<std::size_t>(Art::Sparkle), kFirstOwn = static_cast<std::size_t>(Art::Shadow);
constexpr std::array<int, kFirstOwn> kArtNumbers = {13, 14, 16, 8, 11, 57, 78, 79, 46, 45, 12, 13, 0, 52};

// This mod's own, drawn here: nothing in them is RAC3's.
std::vector<EffectPicture> own_pictures();

}  // namespace rac3::qwack_o_ray
