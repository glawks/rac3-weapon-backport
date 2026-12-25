// SPDX-License-Identifier: GPL-3.0-or-later
// The pictures the rockets' glows are drawn with. No engine calls here.
#pragma once

#include <array>
#include <vector>

#include "shared/effect_picture.hpp"
#include "shared/glow_quads.hpp"

namespace rac3::annihilator {

constexpr int kGlow = 0, kArc = 1;
// Which of RAC3's effect pictures each is.
constexpr std::array<int, 2> kArtNumbers = {kGlowPicture, kArcPicture};

// This mod's own: nothing in them is RAC3's.
std::vector<EffectPicture> own_pictures();

}  // namespace rac3::annihilator
