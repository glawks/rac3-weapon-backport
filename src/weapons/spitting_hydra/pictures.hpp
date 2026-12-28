// SPDX-License-Identifier: GPL-3.0-or-later
// The pictures the arcs, marks and flashes are drawn with. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "shared/effect_picture.hpp"

namespace rac3::spitting_hydra {

enum class Art { Mark, Band, Flash, Ring, Halo, Count };
constexpr std::size_t kArts = static_cast<std::size_t>(Art::Count);

// Which of RAC3's effect pictures each is.
constexpr std::array<int, kArts> kArtNumbers = {31, 43, 57, 61, 11};

// This mod's own, drawn here: nothing in them is RAC3's.
std::vector<EffectPicture> own_pictures();

}  // namespace rac3::spitting_hydra
