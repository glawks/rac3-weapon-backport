// SPDX-License-Identifier: GPL-3.0-or-later
// The files the Qwack-O-Ray is drawn and heard with: from the player's own RAC3 where they have it, and this mod's own
// for whatever is missing. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "shared/effect_picture.hpp"
#include "weapons/qwack_o_ray/balance.hpp"
#include "weapons/qwack_o_ray/flock.hpp"
#include "weapons/qwack_o_ray/gun.hpp"
#include "weapons/qwack_o_ray/parts.hpp"

namespace rac3::qwack_o_ray {

// V5's gun has its own sounds, and each class of duck.
enum class Clip { Ray, LastRay, Turn, LastTurn, Quack, RunnerQuack, Ends, RunnerEnds, Peck, Bounce, Burst, Count };
constexpr std::size_t kClips = static_cast<std::size_t>(Clip::Count);

struct Sound {
    std::string file;    // in the mod's folder
    float range = 0.0f;  // units: it cannot be heard from further
};

struct Shape {
    std::string mesh;
    float scale = 1.0f;
    bool moves = false;  // it has RAC3's movements
};

// The ducks' bodies: V1 and V2's, V3's, V4's and the Blitzer's.
constexpr std::size_t kBodies = 4;
constexpr std::size_t body_of(Kind kind, std::size_t level) {
    return kind == Kind::Blitzer ? 3 : kind == Kind::Runner ? 2 : level >= 2 ? 1 : 0;
}

struct Assets {
    std::string description = "Hold the ray on an enemy until it turns into a duck. It needs no ammo. Later ducks lay eggs that blow up.";
    std::string icon;                        // on the wheel and the HUD
    std::vector<std::string> menu_pictures;  // on the Weapons screen, for each level
    std::vector<EffectPicture> pictures;     // of each Art
    std::array<Sound, kClips> sounds;
    std::vector<Gun> guns;  // for each level. The mod has none of its own: RAC2's Lancer is held then
    std::array<Shape, kBodies> ducks;
    Shape egg, feather;
    Points::Table points;   // where the Blitzer's are
};

// The mod's own.
Assets own_assets();

// The same with everything `data`, RAC3's data folder, has. It is made in `folder`, the mod's, the
// first time and kept until an update replaces that folder. `say` gets a line for each part.
Assets rac3_assets(const std::filesystem::path& data, const std::filesystem::path& folder,
                   const std::function<void(const std::string&)>& say);

}  // namespace rac3::qwack_o_ray
