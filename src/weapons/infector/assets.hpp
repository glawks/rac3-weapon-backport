// SPDX-License-Identifier: GPL-3.0-or-later
// The files the Infector is drawn and heard with: from the player's own RAC3 where they have it, and this mod's own
// for whatever is missing. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "shared/effect_picture.hpp"
#include "weapons/infector/balance.hpp"
#include "weapons/infector/blobs.hpp"
#include "weapons/infector/gun.hpp"

namespace rac3::infector {

// The two guns have their own shot and empty sounds: V1 to V4's first, then V5's. The others are the blobs'.
enum class Clip { Shot, LastShot, Empty, LastEmpty, Bounce, Burst, BombBurst, SmallBurst, Count };
constexpr std::size_t kClips = static_cast<std::size_t>(Clip::Count);
constexpr Clip clip_of(Noise noise, bool last) {
    switch (noise) {
    case Noise::Shot: return last ? Clip::LastShot : Clip::Shot;
    case Noise::Empty: return last ? Clip::LastEmpty : Clip::Empty;
    case Noise::Bounce: return Clip::Bounce;
    case Noise::Burst: return Clip::Burst;
    case Noise::BombBurst: return Clip::BombBurst;
    default: return Clip::SmallBurst;
    }
}

struct Sound {
    std::vector<std::string> files;  // in the mod's folder. One of them is played each time
    float range = 0.0f;              // units: it cannot be heard from further
};

struct Shape {
    std::string mesh;
    float scale = 1.0f;  // times a blob's own size
};

struct Assets {
    std::string description = "Infects enemies, who then turn on each other until the infection ends. V5 throws a bomb that infects everyone near it.";
    std::string icon;                        // on the wheel and the HUD
    std::vector<std::string> menu_pictures;  // on the Weapons screen, for each level
    std::vector<EffectPicture> pictures;     // of each Art
    std::array<Sound, kClips> sounds;
    std::vector<Gun> guns;  // for each level. The mod has none of its own: RAC2's Lancer is held then
    Shape blob;
};

// The mod's own.
Assets own_assets();

// The same with everything `data`, RAC3's data folder, has. It is made in `folder`, the mod's, the
// first time and kept until an update replaces that folder. `say` gets a line for each part.
Assets rac3_assets(const std::filesystem::path& data, const std::filesystem::path& folder,
                   const std::function<void(const std::string&)>& say);

}  // namespace rac3::infector
