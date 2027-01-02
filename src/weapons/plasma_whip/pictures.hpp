// SPDX-License-Identifier: GPL-3.0-or-later
// The pictures its effects are drawn with. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "shared/effect_picture.hpp"

namespace rac3::plasma_whip {

enum class Art {
    Rope, Strand, Mark, Flame, Trail,            // effects
    Fire, Frost, Dark, Smoke, Spark, Rock,       // particles
    Wisp1, Wisp2, Wisp3, Wisp4,
    Ring,                                        // this mod's own, always: RAC3's is a model
    Count
};
constexpr std::size_t kArts = static_cast<std::size_t>(Art::Count);

// Which of RAC3's effect pictures each is. From kFirstParticle on: which of its particles' pictures. The ones from
// kFirstOwn on are not RAC3's.
constexpr std::array<int, kArts> kArtNumbers = {14, 43, 11, 23, 6, 12, 27, 21, 0, 14, 49, 53, 54, 55, 56, -1};
constexpr std::size_t kFirstParticle = static_cast<std::size_t>(Art::Fire);
constexpr std::size_t kFirstOwn = static_cast<std::size_t>(Art::Ring);

// This mod's own, drawn here: nothing in them is RAC3's.
std::vector<EffectPicture> own_pictures();

}  // namespace rac3::plasma_whip
