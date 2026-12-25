// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

#include "custom-weapon-framework/service.h"
#include "shared/balance_mode.hpp"
#include "shared/targeting.hpp"
#include "weapons/disc_blade/assets.hpp"
#include "weapons/disc_blade/balance.hpp"
#include "weapons/disc_blade/discs.hpp"

namespace rac3::disc_blade {

// Part of the players' saves: never change it.
constexpr const char* kId = "rac3-weapons/disc-blade-gun";

const Balance& balance(BalanceMode mode);

// How the Disc Blade Gun is described to the framework. It points into `assets`.
orw_weapon_desc describe(BalanceMode mode, const Assets& assets);

// Where a shot leaves the gun, and the ways it may go. All but `from` are unit vectors.
struct Stance {
    Vec from;
    Vec ahead;      // the way his body faces, or in first person the camera
    Vec side;       // the hero's own
    Vec camera_up;  // in first person
};

// What it needs of the game, so that tests can stand in for it.
class Game {
public:
    virtual ~Game() = default;
    // Whether the level is being played. The trigger comes in menus, scenes and a level's first tick too,
    // when the game's collision and mobys must not be asked.
    virtual bool playing() = 0;
    // Keeps the stock gun it borrows the look of from marking targets, for this tick.
    virtual void hide_stock_targeting() = 0;
    // Whether the hero is in a state where guns fire, and whether he aims in first person.
    virtual bool may_fire() = 0;
    virtual bool aiming() = 0;
    // The best enemy or breakable in `cone`, seen from the gun, and marks it. False for none.
    virtual bool target(const Cone& cone, Candidate& found) = 0;
    // The same along the camera, in first person, without a mark.
    virtual bool target_in_sight(const Cone& cone, Candidate& found) = 0;
    // Where `target` stands. False when it is gone.
    virtual bool place(Target target, Vec& at) = 0;
    // `muzzle` is in the gun's own axes. False when there is no gun to be found.
    virtual bool stance(Vec muzzle, Stance& out) = 0;
    // A shot left just now, from V5's gun or the other.
    virtual void fired(Vec muzzle, bool last) = 0;
    // He pressed fire without ammo.
    virtual void click(bool last) = 0;
    virtual void start_firing_pose() = 0;
    virtual void hold_firing_pose() = 0;
};

// Registers it and answers its trigger from then on: its shots go into `discs`. `game` and `discs` must
// outlive the framework's use of them. Returns the framework's ORW_OK or ORW_E_* and writes its handle into `weapon`.
std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, const Assets& assets, Game& game,
                             Discs& discs, std::uint32_t& weapon);

}  // namespace rac3::disc_blade
