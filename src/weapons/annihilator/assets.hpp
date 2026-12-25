// SPDX-License-Identifier: GPL-3.0-or-later
// The files the Annihilator is drawn and heard with: from the player's own RAC3 where they have it, and this
// mod's own for whatever is missing. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "shared/effect_picture.hpp"
#include "weapons/annihilator/gun.hpp"

namespace rac3::annihilator {

// The two guns have their own shot and empty click, and V5's rocket its own blast.
enum class Noise { Shot, LastShot, Empty, LastEmpty, Blast, LastBlast, MineBounce, MineBurst, SeekerBurst, Count };

struct Clip {
    std::string file;    // in the mod's folder
    float range = 0.0f;  // units: it cannot be heard from further
};

// Something that flies, along its own +X.
struct Shape {
    std::string mesh;    // in the mod's folder
    float scale = 1.0f;
};

struct Assets {
    std::string description = "Fires fast rockets that fly straight. From V2 they throw mines where they hit.";
    std::string icon;                        // on the wheel and the HUD
    std::vector<std::string> menu_pictures;  // on the Weapons screen, for each level
    std::vector<EffectPicture> pictures;     // of each of kArtNumbers
    std::array<Clip, static_cast<std::size_t>(Noise::Count)> noises;
    std::vector<Gun> guns;  // for each level. The mod has none of its own: RAC2's Lancer is held then
    Shape rocket, last_rocket, mine, heavy_mine, seeker;
};

// The mod's own.
Assets own_assets();

// The same with everything `data`, RAC3's data folder, has. It is made in `folder`, the mod's, the
// first time and kept until an update replaces that folder. `say` gets a line for each part.
Assets rac3_assets(const std::filesystem::path& data, const std::filesystem::path& folder,
                   const std::function<void(const std::string&)>& say);

}  // namespace rac3::annihilator
