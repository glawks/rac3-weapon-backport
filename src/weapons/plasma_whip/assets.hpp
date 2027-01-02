// SPDX-License-Identifier: GPL-3.0-or-later
// The files the Plasma Whip is drawn and heard with: from the player's own RAC3 where they have it, and this mod's own
// for whatever is missing. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "shared/effect_picture.hpp"
#include "weapons/plasma_whip/balance.hpp"

namespace rac3::plasma_whip {

// V3 and up have a hum and a swing of their own.
enum class Clip { Hum, StrongHum, Swing, StrongSwing, Hit, Empty, Wave, Count };
constexpr std::size_t kClips = static_cast<std::size_t>(Clip::Count);
constexpr Clip hum_of(std::size_t level) { return level < 2 ? Clip::Hum : Clip::StrongHum; }
constexpr Clip swing_of(std::size_t level) { return level < 2 ? Clip::Swing : Clip::StrongSwing; }

struct Sound {
    std::string file;    // in the mod's folder
    float range = 0.0f;  // units: it cannot be heard from further
};

struct Handle {
    std::string model;   // a .glb in the mod's folder: what does not glow on it
    std::string glow;    // what does, "" when nothing does
    std::string whole;   // both in one, for the menus and when it is thrown
    float scale = 1.0f;
};

struct Shape {
    std::string mesh;
    float scale = 1.0f;
};

struct Assets {
    std::string description = "A whip of plasma with a long reach that strikes every enemy it touches. Jump to slam it, or hold R1 to throw it.";
    std::string icon;                        // on the wheel and the HUD
    std::vector<std::string> menu_pictures;  // on the Weapons screen, for each level
    std::vector<EffectPicture> pictures;     // of each Art
    std::array<Sound, kClips> sounds;
    Handle handle;
    Shape link, tip;                         // of the whip: eight of the one and then the other
};

// The mod's own.
Assets own_assets();

// The same with everything `data`, RAC3's data folder, has. It is made in `folder`, the mod's, the
// first time and kept until an update replaces that folder. `say` gets a line for each part.
Assets rac3_assets(const std::filesystem::path& data, const std::filesystem::path& folder,
                   const std::function<void(const std::string&)>& say);

}  // namespace rac3::plasma_whip
