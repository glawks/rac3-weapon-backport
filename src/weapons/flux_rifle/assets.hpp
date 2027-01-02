// SPDX-License-Identifier: GPL-3.0-or-later
// The files the Flux Rifle is drawn and heard with: from the player's own RAC3 where they have it, and this
// mod's own for whatever is missing. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "shared/effect_picture.hpp"
#include "weapons/flux_rifle/gun.hpp"

namespace rac3::flux_rifle {

constexpr std::size_t kNoises = static_cast<std::size_t>(Noise::Count);

struct Clip {
    std::vector<std::string> files;  // in the mod's folder: one of them each time
    float range = 0.0f;              // units: it cannot be heard from further
};

struct Assets {
    std::string description = "Fires one strong shot a second. Aim in first person for its scope: R1 zooms in and R2 out. From V2 on that shot goes through an enemy.";
    std::string icon;                        // on the wheel and the HUD
    std::vector<std::string> menu_pictures;  // on the Weapons screen, for each level
    std::vector<EffectPicture> pictures;     // of each Art
    std::vector<EffectPicture> lenses;       // of each Lens
    std::array<Clip, kNoises> noises;
    std::vector<Gun> guns;  // for each level. The mod has none of its own: RAC2's Lancer is held then
};

// The mod's own.
Assets own_assets();

// The same with everything `data`, RAC3's data folder, has. It is made in `folder`, the mod's, the
// first time and kept until an update replaces that folder. `say` gets a line for each part.
Assets rac3_assets(const std::filesystem::path& data, const std::filesystem::path& folder,
                   const std::function<void(const std::string&)>& say);

}  // namespace rac3::flux_rifle
