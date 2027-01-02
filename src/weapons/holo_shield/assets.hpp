// SPDX-License-Identifier: GPL-3.0-or-later
// The files the Holo Shield Glove is drawn and heard with: from the player's own RAC3 where they have it, and this mod's
// own for whatever is missing. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "shared/effect_picture.hpp"
#include "weapons/holo_shield/balance.hpp"

namespace rac3::holo_shield {

constexpr float kGloveScale = 0.020905867218971252f;  // its classes' own (+0x24)

enum class Clip { Empty, Throw, Refused, Unfold, Hit, Hum, Count };
constexpr std::size_t kClips = static_cast<std::size_t>(Clip::Count);

struct Sound {
    std::vector<std::string> files;  // in the mod's folder. One of them is played each time
    float range = 0.0f;              // units: it cannot be heard from further
};

struct Shape {
    std::string mesh;
    float scale = 1.0f;
};

struct Assets {
    std::string description = "Throws shields of light that stop enemy shots, but not yours. Later ones drain and strike enemies.";
    std::string icon;                        // on the wheel and the HUD
    std::vector<std::string> menu_pictures;  // on the Weapons screen, for each level
    std::vector<EffectPicture> pictures;     // of each Art
    std::array<Sound, kClips> sounds;
    std::array<Shape, kLevels> gloves;       // at each level
    Shape shield;                            // its body, as wide and high as RAC3's unscaled by its axes
};

// The mod's own.
Assets own_assets();

// The same with everything `data`, RAC3's data folder, has. It is made in `folder`, the mod's, the
// first time and kept until an update replaces that folder. `say` gets a line for each part.
Assets rac3_assets(const std::filesystem::path& data, const std::filesystem::path& folder,
                   const std::function<void(const std::string&)>& say);

}  // namespace rac3::holo_shield
