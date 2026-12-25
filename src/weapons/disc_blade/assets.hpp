// SPDX-License-Identifier: GPL-3.0-or-later
// The files the Disc Blade Gun is drawn and heard with: from the player's own RAC3 where they have it, and this
// mod's own for whatever is missing. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "shared/effect_picture.hpp"
#include "weapons/disc_blade/gun.hpp"

namespace rac3::disc_blade {

// The two guns have their own shot and empty click. RAC3 has another sound for metal enemies, but which of
// RAC2's are metal is not known.
enum class Noise { Shot, LastShot, Empty, LastEmpty, Hum, Bounce, Hit, Burst, Count };

struct Clip {
    std::string file;    // in the mod's folder
    float range = 0.0f;  // units: it cannot be heard from further
};

struct DiscModel {
    std::string file = "assets/disc_blade.glb";
    float size = 14.0f;  // times what RAC3 scales its own by
};

struct Assets {
    std::string description = "Throws blades that bounce off walls. From V3 they go from enemy to enemy.";
    std::string icon;                        // on the wheel and the HUD
    std::vector<std::string> menu_pictures;  // on the Weapons screen, for each level
    std::vector<EffectPicture> pictures;     // of each Art
    std::array<Clip, static_cast<std::size_t>(Noise::Count)> noises;
    DiscModel disc;
    std::vector<Gun> guns;  // for each level. The mod has none of its own: RAC2's Lancer is held then
};

// The mod's own.
Assets own_assets();

// The same with everything `data`, RAC3's data folder, has. It is made in `folder`, the mod's, the
// first time and kept until an update replaces that folder. `say` gets a line for each part.
Assets rac3_assets(const std::filesystem::path& data, const std::filesystem::path& folder,
                   const std::function<void(const std::string&)>& say);

}  // namespace rac3::disc_blade
