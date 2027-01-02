// SPDX-License-Identifier: GPL-3.0-or-later
// The files the Suck Cannon is drawn and heard with: from the player's own RAC3 where they have it, and this mod's own
// for whatever is missing. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "shared/effect_picture.hpp"
#include "weapons/suck_cannon/balance.hpp"
#include "weapons/suck_cannon/gun.hpp"

namespace rac3::suck_cannon {

// The two guns have their own sounds: V1 to V4's first, then V5's.
enum class Clip { Suck, LastSuck, Swallow, LastSwallow, Shot, LastShot, Crate, Count };
constexpr std::size_t kClips = static_cast<std::size_t>(Clip::Count);

struct Sound {
    std::string file;    // in the mod's folder
    float range = 0.0f;  // units: it cannot be heard from further
};

struct Shape {
    std::string mesh;
    float scale = 1.0f;
};

struct Assets {
    std::string description = "Sucks in small enemies and crates, then shoots them out again. V5 shoots them as comets that blow up.";
    std::string icon;                        // on the wheel and the HUD
    std::vector<std::string> menu_pictures;  // on the Weapons screen, for each level
    std::vector<EffectPicture> pictures;     // of each Art
    std::array<Sound, kClips> sounds;
    std::vector<Gun> guns;  // for each level. The mod has none of its own: RAC2's Lancer is held then
    Shape crate;            // flies in place of what the level has no model of. This mod's own in any case
};

// The mod's own.
Assets own_assets();

// The same with everything `data`, RAC3's data folder, has. It is made in `folder`, the mod's, the
// first time and kept until an update replaces that folder. `say` gets a line for each part.
Assets rac3_assets(const std::filesystem::path& data, const std::filesystem::path& folder,
                   const std::function<void(const std::string&)>& say);

}  // namespace rac3::suck_cannon
