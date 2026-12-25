// SPDX-License-Identifier: GPL-3.0-or-later
// The Annihilator as the framework knows it, and its trigger: annihilator_update and annihilator_fire
// (NTSC-U func_L01_0036D5A0). No engine calls here.
#pragma once

#include <cstddef>
#include <cstdint>

#include "custom-weapon-framework/service.h"
#include "shared/balance_mode.hpp"
#include "shared/targeting.hpp"
#include "weapons/annihilator/assets.hpp"
#include "weapons/annihilator/balance.hpp"
#include "weapons/annihilator/shots.hpp"

namespace rac3::annihilator {

// Part of the players' saves: never change it.
constexpr const char* kId = "rac3-weapons/annihilator";

// Where a rocket leaves the gun, in the gun's own axes. The two guns' point 0 is the same place: the end of the
// barrel (docs/annihilator/ANNIHILATOR_RAC3_VALUES.md).
constexpr Vec kMuzzle = {0.2164f, -1.0966f, 0.0f};

const Balance& balance(BalanceMode mode);

// How the Annihilator is described to the framework. It points into `assets`.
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
    // Whether the hero is in a state where guns fire and has had this one out for long enough.
    virtual bool may_fire() = 0;
    // True while he aims in first person.
    virtual bool aiming() = 0;
    // True in the states that turn the gun by themselves, where shots follow its barrel.
    virtual bool gun_turns() = 0;
    // True until the gun is back from its recoil.
    virtual bool recoiling() = 0;
    // The best enemy or breakable in `cone`, seen from the hero's chest the way he aims. False for none.
    virtual bool target(const Cone& cone, Candidate& found) = 0;
    // Where to aim at `target` now. False unless it is an enemy, alive and in the picture.
    virtual bool holds(Target target, Vec& aim) = 0;
    // Shows the player that `found` is locked on to, for this tick.
    virtual void mark(const Candidate& found) = 0;
    // A crate or the like right in front of the gun, if there is one.
    virtual bool breakable_at_muzzle(Candidate& found) = 0;
    // Where a shot leaves the gun, short of any wall, and which way its barrel or his sight points.
    virtual bool muzzle(Vec offset, Vec& from, Vec& direction) = 0;
    // The way his body faces.
    virtual Vec forward() = 0;
    // A rocket left at `level` (from 0).
    virtual void fired(std::size_t level) = 0;
    // The click of a gun with no ammo left, V5's or the other.
    virtual void click(bool last) = 0;
    virtual void start_firing_pose() = 0;
    virtual void hold_firing_pose() = 0;
};

// Registers it and answers its trigger from then on: its rockets go into `shots`. `game` and `shots` must
// outlive the framework's use of them. Returns the framework's ORW_OK or ORW_E_* and writes its handle into `weapon`.
std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, const Assets& assets, Game& game,
                             Shots& shots, std::uint32_t& weapon);

}  // namespace rac3::annihilator
