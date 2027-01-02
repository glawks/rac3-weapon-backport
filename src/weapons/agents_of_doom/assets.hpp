// SPDX-License-Identifier: GPL-3.0-or-later
// The files the Agents of Doom are drawn and heard with: from the player's own RAC3 where they have it, and this mod's
// own for whatever is missing. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "shared/effect_picture.hpp"
#include "weapons/agents_of_doom/balance.hpp"
#include "weapons/agents_of_doom/field.hpp"
#include "weapons/agents_of_doom/parts.hpp"

namespace rac3::agents_of_doom {

constexpr float kGloveScale = 0.011895767413079739f;  // its class's own (+0x24)

enum class Clip { Empty, Spawn, Step, OtherStep, Bullet, Rocket, Burst, Jets, Count };
constexpr std::size_t kClips = static_cast<std::size_t>(Clip::Count);
constexpr Clip clip_of(Noise noise) {
    switch (noise) {
    case Noise::Empty: return Clip::Empty;
    case Noise::Spawn: return Clip::Spawn;
    case Noise::Step: return Clip::Step;
    case Noise::OtherStep: return Clip::OtherStep;
    case Noise::Bullet: return Clip::Bullet;
    case Noise::Rocket: return Clip::Rocket;
    default: return Clip::Burst;
    }
}

struct Sound {
    std::vector<std::string> files;  // in the mod's folder. One of them is played each time
    float range = 0.0f;              // units: it cannot be heard from further
};

struct Shape {
    std::string mesh;
    float scale = 1.0f;
};

// The agents' three bodies: bare, with a gun, and with rockets.
constexpr std::size_t kBodies = 3;
constexpr std::size_t body_of(std::size_t level) { return level == 0 ? 0 : level + 1 < kLevels ? 1 : 2; }

struct Assets {
    std::string description = "Throws little robots that run at enemies and blow up. Later ones shoot, and V5's fly and fire rockets.";
    std::string icon;                        // on the wheel and the HUD
    std::vector<std::string> menu_pictures;  // on the Weapons screen, for each level
    std::vector<EffectPicture> pictures;     // of each Art
    std::array<Sound, kClips> sounds;
    std::string glove;  // the mod has none of its own: RAC2's Bomb Glove is worn then
    Shape pod, rocket;
    std::array<Shape, kBodies> agents;
    bool moves = false;       // the agents' meshes have RAC3's movements
    PartPlaces::Table parts;  // and these are where their parts are then
};

// The mod's own.
Assets own_assets();

// The same with everything `data`, RAC3's data folder, has. It is made in `folder`, the mod's, the
// first time and kept until an update replaces that folder. `say` gets a line for each part.
Assets rac3_assets(const std::filesystem::path& data, const std::filesystem::path& folder,
                   const std::function<void(const std::string&)>& say);

}  // namespace rac3::agents_of_doom
