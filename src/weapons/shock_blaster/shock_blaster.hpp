// SPDX-License-Identifier: GPL-3.0-or-later
// The Shock Blaster as the framework knows it, and its trigger. No engine calls here.
#pragma once

#include <cstddef>
#include <cstdint>

#include "custom-weapon-framework/service.h"
#include "shared/balance_mode.hpp"
#include "weapons/shock_blaster/assets.hpp"
#include "weapons/shock_blaster/balance.hpp"
#include "weapons/shock_blaster/blaster.hpp"

namespace rac3::shock_blaster {

// Part of the players' saves: never change it.
constexpr const char* kId = "rac3-weapons/shock_blaster";

// Where the two guns' shots leave, in their own axes. V1 to V4's is the gun's point 0, worked out from its joints
// (docs/shock_blaster/SHOCK_BLASTER_RAC3_VALUES.md). V5's is shock_cannon_muzzle_offset, and its beam is seen from the
// gun's point 0, which is worked out too.
constexpr Vec kMuzzle = {0.3305f, -0.9532f, 0.0f}, kLastMuzzle = {0.2f, -0.83f, 0.0f}, kLastTip = {0.1269f, -0.7298f, 0.0f};
constexpr Vec muzzle_of(std::size_t level) { return level + 1 == kLevels ? kLastMuzzle : kMuzzle; }
constexpr Vec tip_of(std::size_t level) { return level + 1 == kLevels ? kLastTip : kMuzzle; }

const Balance& balance(BalanceMode mode);

// How the Shock Blaster is described to the framework. It points into `assets`.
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
    // Whether the last shot's pose is still up.
    virtual bool raised() = 0;
    // False when there is no gun to be found.
    virtual bool stance(std::size_t level, Stance& out) = 0;
    virtual Field& field() = 0;
    virtual void start_firing_pose() = 0;
    virtual void hold_firing_pose() = 0;
    // The controller, at a shot.
    virtual void shake() = 0;
};

// Registers it and answers its trigger from then on, with `blaster`. `game` and `blaster` must outlive the framework's
// use of them. Returns the framework's ORW_OK or ORW_E_* and writes its handle into `weapon`.
std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, const Assets& assets, Game& game,
                             Blaster& blaster, std::uint32_t& weapon);

}  // namespace rac3::shock_blaster
