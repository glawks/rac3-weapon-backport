// SPDX-License-Identifier: GPL-3.0-or-later
// The pictures its shots are drawn with. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "shared/effect_picture.hpp"

namespace rac3::shock_blaster {

enum class Art {
    Wave, Lava, Halo, Specks, Soft, Ring, Beam, Band, Star,          // effects
    Fire, BlueFire, Ember, Glint, Bolt1, Bolt2, Bolt3, Bolt4, Disc,  // particles
    Ray, Flare1, Flare2, Flare3, Lamp,
    Count
};
constexpr std::size_t kArts = static_cast<std::size_t>(Art::Count);

// Which of RAC3's effect pictures each is. From kFirstParticle on: which of its particles' pictures.
constexpr std::array<int, kArts> kArtNumbers = {23, 10, 11, 26, 44, 61, 69, 43, 49, 12, 27, 18, 21, 53, 54, 55, 56, 34, 25, 44, 45, 46, 24};
constexpr std::size_t kFirstParticle = static_cast<std::size_t>(Art::Fire);

// This mod's own, drawn here: nothing in them is RAC3's.
std::vector<EffectPicture> own_pictures();

}  // namespace rac3::shock_blaster
