// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

#include "custom-weapon-framework/service.h"
#include "shared/balance_mode.hpp"
#include "weapons/rift_inducer/assets.hpp"
#include "weapons/rift_inducer/balance.hpp"
#include "weapons/rift_inducer/rifts.hpp"

namespace rac3::rift_inducer {

// Part of the players' saves: never change it.
constexpr const char* kId = "rac3-weapons/rift-inducer";

const Balance& balance(BalanceMode mode);

// How the Rift Inducer is described to the framework. It points into `assets`.
orw_weapon_desc describe(BalanceMode mode, const Assets& assets);

// What it needs of the game, so that tests can stand in for it.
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
    // Where a shot leaves the gun, `muzzle` being in the gun's own axes, and which way. `up` is the
    // level's and `side` the hero's own. False when there is no gun to be found.
    virtual bool aim(Vec muzzle, Vec& from, Vec& along, Vec& up, Vec& side) = 0;
    // A shot left just now, `muzzle` as for aim(), from V5's gun or the other.
    virtual void fired(Vec muzzle, bool ripper) = 0;
    // He pressed fire without ammo.
    virtual void click(bool ripper) = 0;
    virtual void start_firing_pose() = 0;
    virtual void hold_firing_pose() = 0;
};

// Registers it and answers its trigger from then on: its shots go into `rifts`. `game` and `rifts` must
// outlive the framework's use of them. Returns the framework's ORW_OK or ORW_E_* and writes its handle into `weapon`.
std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, const Assets& assets, Game& game,
                             Rifts& rifts, std::uint32_t& weapon);

}  // namespace rac3::rift_inducer
