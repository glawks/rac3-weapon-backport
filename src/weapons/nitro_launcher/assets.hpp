// SPDX-License-Identifier: GPL-3.0-or-later
// The files the Nitro Launcher is drawn and heard with: from the player's own RAC3 where they have it, and this
// mod's own for whatever is missing. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "shared/effect_picture.hpp"
#include "weapons/nitro_launcher/gun.hpp"

namespace rac3::nitro_launcher {

// The two guns have their own shot and empty click.
enum class Noise { Shot, LastShot, Empty, LastEmpty, Blast, Count };

struct Clip {
    std::string file;    // in the mod's folder
    float range = 0.0f;  // units: it cannot be heard from further
};

struct Shape {
    std::string mesh;    // in the mod's folder
    float scale = 1.0f;
};

struct Assets {
    std::string description = "Lobs explosive charges a short way, with a wide blast.";
    std::string icon;                        // on the wheel and the HUD
    std::vector<std::string> menu_pictures;  // on the Weapons screen, for each level
    std::vector<EffectPicture> pictures;     // of each of kArtNumbers
    std::array<Clip, static_cast<std::size_t>(Noise::Count)> noises;
    std::vector<Gun> guns;  // for each level. The mod has none of its own: RAC2's Lancer is held then
    Shape charge;
};

// The mod's own.
Assets own_assets();

// The same with everything `data`, RAC3's data folder, has. It is made in `folder`, the mod's, the
// first time and kept until an update replaces that folder. `say` gets a line for each part.
Assets rac3_assets(const std::filesystem::path& data, const std::filesystem::path& folder,
                   const std::function<void(const std::string&)>& say);

}  // namespace rac3::nitro_launcher
