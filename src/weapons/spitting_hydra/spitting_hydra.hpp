// SPDX-License-Identifier: GPL-3.0-or-later
// The Spitting Hydra as the framework knows it, and its trigger. No engine calls here.
#pragma once

#include <cstddef>
#include <cstdint>

#include "custom-weapon-framework/service.h"
#include "shared/balance_mode.hpp"
#include "weapons/spitting_hydra/assets.hpp"
#include "weapons/spitting_hydra/balance.hpp"
#include "weapons/spitting_hydra/storm.hpp"

namespace rac3::spitting_hydra {

// Part of the players' saves: never change it.
constexpr const char* kId = "rac3-weapons/spitting_hydra";

// The two guns' points 0 and 1 in their own axes, worked out from their joints (docs/spitting_hydra/SPITTING_HYDRA_RAC3_VALUES.md):
// where the arcs leave, and where those of the charge end.
constexpr Vec kMuzzle = {0.0993f, -0.8222f, 0.0f}, kLastMuzzle = {0.0146f, -0.8545f, 0.0f};
constexpr Vec kBody = {0.2637f, -0.1006f, 0.0f}, kLastBody = {0.1453f, -0.2736f, 0.0f};
constexpr Vec muzzle_of(std::size_t level) { return level + 1 == kLevels ? kLastMuzzle : kMuzzle; }
constexpr Vec body_of(std::size_t level) { return level + 1 == kLevels ? kLastBody : kBody; }

const Balance& balance(BalanceMode mode);

// How the Spitting Hydra is described to the framework. It points into `assets`.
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
    // False when there is no gun to be found.
    virtual bool stance(std::size_t level, Stance& out) = 0;
    virtual Field& field() = 0;
    virtual Particles& particles() = 0;
    virtual void start_firing_pose() = 0;
    virtual void hold_firing_pose() = 0;
    // The controller, at a shot.
    virtual void shake() = 0;
};

// Registers it and answers its trigger from then on, with `storm`. `game` and `storm` must outlive the framework's
// use of them. Returns the framework's ORW_OK or ORW_E_* and writes its handle into `weapon`.
std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, const Assets& assets, Game& game,
                             Storm& storm, std::uint32_t& weapon);

}  // namespace rac3::spitting_hydra
