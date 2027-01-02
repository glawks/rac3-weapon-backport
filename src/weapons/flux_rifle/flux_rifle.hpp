// SPDX-License-Identifier: GPL-3.0-or-later
// The Flux Rifle as the framework knows it, and its trigger. No engine calls here.
#pragma once

#include <cstddef>
#include <cstdint>

#include "custom-weapon-framework/service.h"
#include "shared/balance_mode.hpp"
#include "weapons/flux_rifle/assets.hpp"
#include "weapons/flux_rifle/balance.hpp"
#include "weapons/flux_rifle/rifle.hpp"

namespace rac3::flux_rifle {

// Part of the players' saves: never change it.
constexpr const char* kId = "rac3-weapons/flux_rifle";

// Where its shots leave, in the gun's own axes: RAC3's point 1 of it, worked out from its joints
// (docs/flux_rifle/FLUX_RIFLE_RAC3_VALUES.md).
constexpr Vec kMuzzle = {0.1441f, -1.0804f, -0.0008f};

const Balance& balance(BalanceMode mode);

// How the Flux Rifle is described to the framework. It points into `assets`.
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
    virtual bool stance(Stance& out) = 0;
    virtual Field& field() = 0;
    virtual void start_firing_pose() = 0;
    virtual void hold_firing_pose() = 0;
    // The gun's own movement and the controller, at a shot.
    virtual void kick() = 0;
};

// Registers it and answers its trigger from then on, with `rifle`. `game` and `rifle` must outlive the framework's
// use of them. Returns the framework's ORW_OK or ORW_E_* and writes its handle into `weapon`.
std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, const Assets& assets, Game& game,
                             Rifle& rifle, std::uint32_t& weapon);

}  // namespace rac3::flux_rifle
