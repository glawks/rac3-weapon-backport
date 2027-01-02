// SPDX-License-Identifier: GPL-3.0-or-later
// The N60 Storm as the framework knows it, and its trigger. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "custom-weapon-framework/service.h"
#include "shared/balance_mode.hpp"
#include "shared/targeting.hpp"
#include "weapons/n60_storm/assets.hpp"
#include "weapons/n60_storm/balance.hpp"
#include "weapons/n60_storm/storm.hpp"

namespace rac3::n60_storm {

// Part of the players' saves: never change it.
constexpr const char* kId = "rac3-weapons/n60_storm";

// Where the two guns' shots leave, in their own axes: n60_muzzle_offset_first and its second, and the N90's left
// and right. The barrel points along -y, and the top is at +x.
constexpr std::array<Vec, 2> kMuzzles = {{{0.2f, -0.6f, 0.2f}, {0.2f, -0.6f, -0.2f}}};
constexpr std::array<Vec, 2> kLastMuzzles = {{{0.16f, -1.4f, 0.0f}, {-0.16f, -1.4f, 0.0f}}};
constexpr const std::array<Vec, 2>& muzzles_of(std::size_t level) { return level + 1 == kLevels ? kLastMuzzles : kMuzzles; }

const Balance& balance(BalanceMode mode);

// How the N60 Storm is described to the framework. It points into `assets`.
orw_weapon_desc describe(BalanceMode mode, const Assets& assets);

// What it needs of the game besides Field, so that tests can stand in for it.
class Game {
public:
    virtual ~Game() = default;
    // Whether the level is being played. The trigger comes in menus, scenes and a level's first tick too,
    // when the game's collision and mobys must not be asked.
    virtual bool playing() = 0;
    // Keeps the stock gun it borrows the look of from marking targets, for this tick.
    virtual void hide_stock_targeting() = 0;
    // Whether the hero is in a state where guns fire.
    virtual bool may_fire() = 0;
    // Whether he aims in first person.
    virtual bool aiming() = 0;
    // All but its target. False when there is no gun to be found.
    virtual bool stance(std::size_t level, Stance& out) = 0;
    // The best enemy in `cone` from `from`, the way his body faces.
    virtual bool target(Vec from, const Cone& cone, Candidate& found) = 0;
    // Shows the player which one that is, for this tick.
    virtual void mark(const Candidate& found) = 0;
    virtual Field& field() = 0;
    // At a shot: his pose, the gun's movement and the controller.
    virtual void fired() = 0;
    virtual void hold_firing_pose() = 0;
};

// Registers it and answers its trigger from then on, with `storm`. `game` and `storm` must outlive the framework's
// use of them. Returns the framework's ORW_OK or ORW_E_* and writes its handle into `weapon`.
std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, const Assets& assets, Game& game,
                             Storm& storm, std::uint32_t& weapon);

}  // namespace rac3::n60_storm
