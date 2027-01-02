// SPDX-License-Identifier: GPL-3.0-or-later
// The pictures its effects are drawn with. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "shared/effect_picture.hpp"

namespace rac3::infector {

enum class Art {
    MarkFirst, MarkSecond,        // effects: the landing mark
    Smoke, Glob, Bubble, Spark,   // particles
    Ring, Shadow,                 // this mod's own, always: RAC3's ring is a model
    Count
};
constexpr std::size_t kArts = static_cast<std::size_t>(Art::Count);

// Which of RAC3's effect pictures each is. From kFirstParticle on: which of its particles' pictures. The ones from
// kFirstOwn on are not RAC3's. The gas has none on the level they are read from, and gets Smoke's.
constexpr std::array<int, kArts> kArtNumbers = {88, 87, 0, 57, 16, 14, -1, -1};
constexpr std::size_t kFirstParticle = static_cast<std::size_t>(Art::Smoke);
constexpr std::size_t kFirstOwn = static_cast<std::size_t>(Art::Ring);

// This mod's own, drawn here: nothing in them is RAC3's.
std::vector<EffectPicture> own_pictures();

}  // namespace rac3::infector
