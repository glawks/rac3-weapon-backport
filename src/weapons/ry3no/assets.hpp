// SPDX-License-Identifier: GPL-3.0-or-later
// The files the RY3NO is drawn and heard with: from the player's own RAC3 where they have it, and
// this mod's own for whatever is missing. No engine calls here.
#pragma once

#include <array>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "shared/missile_style.hpp"
#include "weapons/ry3no/gun.hpp"

namespace rac3::ry3no {

enum class Noise { FirstLaunch, LaterLaunch, FirstBlast, Charge, Strike, Empty, Count };

struct Clip {
    std::vector<std::string> files;  // one is picked at random
    float range = 0.0f;              // units: it cannot be heard from further
};

// Every path is in the mod's folder.
struct Assets {
    std::string description = "Fires a volley of missiles that each home in on an enemy.";
    std::string icon;                    // on the wheel and the HUD
    std::vector<std::string> pictures;   // on the Weapons screen, for each level
    std::vector<MissileStyle> missiles;  // for each level
    std::string ray;
    std::array<Clip, static_cast<std::size_t>(Noise::Count)> noises;
    std::vector<Gun> guns;  // for each level. The mod has none of its own: RAC2's Lancer is held then
};

// The mod's own.
Assets own_assets();

// The same with everything `data`, RAC3's data folder, has. It is made in `folder`, the mod's, the
// first time and kept until an update replaces that folder. `say` gets a line for each part.
Assets rac3_assets(const std::filesystem::path& data, const std::filesystem::path& folder,
                   const std::function<void(const std::string&)>& say);

}  // namespace rac3::ry3no
