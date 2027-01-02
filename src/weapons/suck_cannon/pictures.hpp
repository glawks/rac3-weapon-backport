// SPDX-License-Identifier: GPL-3.0-or-later
// The pictures its effects are drawn with. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "shared/effect_picture.hpp"

namespace rac3::suck_cannon {

enum class Art {
    Tube, Arc, Glow,                            // effects
    Smoke, Fire, Spark, Ember, Glint, Burst,    // particles
    Chip, Rock1, Rock2, Rock3,
    Count
};
constexpr std::size_t kArts = static_cast<std::size_t>(Art::Count);

// Which of RAC3's effect pictures each is. From kFirstParticle on: which of its particles' pictures.
constexpr std::array<int, kArts> kArtNumbers = {21, 29, 11, 0, 12, 14, 18, 21, 35, 42, 48, 49, 50};
constexpr std::size_t kFirstParticle = static_cast<std::size_t>(Art::Smoke);

// This mod's own, drawn here: nothing in them is RAC3's.
std::vector<EffectPicture> own_pictures();

}  // namespace rac3::suck_cannon
