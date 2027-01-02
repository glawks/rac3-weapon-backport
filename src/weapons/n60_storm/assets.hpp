// SPDX-License-Identifier: GPL-3.0-or-later
// The files the N60 Storm is drawn and heard with: from the player's own RAC3 where they have it, and this
// mod's own for whatever is missing. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "shared/effect_picture.hpp"
#include "weapons/n60_storm/gun.hpp"

namespace rac3::n60_storm {

// The two guns have their own of each Noise: V1 to V4's first, then V5's.
constexpr std::size_t kNoises = static_cast<std::size_t>(Noise::Count) * 2;
constexpr std::size_t clip_of(Noise noise, bool last) { return static_cast<std::size_t>(noise) * 2 + (last ? 1 : 0); }

struct Clip {
    std::string file;    // in the mod's folder
    float range = 0.0f;  // units: it cannot be heard from further
};

struct Shape {
    std::string mesh;
    float scale = 1.0f;
    bool turns = false;  // its front is +x, to be put where it flies
};

struct Assets {
    std::string description = "Fires a steady stream of bullets. From V2 on they bounce off walls until they meet an enemy.";
    std::string icon;                        // on the wheel and the HUD
    std::vector<std::string> menu_pictures;  // on the Weapons screen, for each level
    std::vector<EffectPicture> pictures;     // of each Art
    std::array<Clip, kNoises> noises;
    std::vector<Gun> guns;  // for each level. The mod has none of its own: RAC2's Lancer is held then
    Shape bullet;           // V5's
};

// The mod's own.
Assets own_assets();

// The same with everything `data`, RAC3's data folder, has. It is made in `folder`, the mod's, the
// first time and kept until an update replaces that folder. `say` gets a line for each part.
Assets rac3_assets(const std::filesystem::path& data, const std::filesystem::path& folder,
                   const std::function<void(const std::string&)>& say);

}  // namespace rac3::n60_storm
