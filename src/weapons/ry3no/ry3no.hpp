// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "custom-weapon-framework/service.h"
#include "shared/balance_mode.hpp"
#include "shared/missiles.hpp"
#include "shared/targeting.hpp"
#include "weapons/ry3no/assets.hpp"
#include "weapons/ry3no/balance.hpp"
#include "weapons/ry3no/rynocirator.hpp"

namespace rac3::ry3no {

// Part of the players' saves: never change it.
constexpr const char* kId = "rac3-weapons/ry3no";

const Balance& balance(BalanceMode mode);

// How the RY3NO is described to the framework, with what it is shown with (no gun: the Lancer).
// Its strings are constants and `assets`'.
orw_weapon_desc describe(BalanceMode mode, const Assets& assets);

// What it needs of the game, so that tests can stand in for it.
class Game {
public:
    virtual ~Game() = default;
    // Whether the level is being played. The trigger comes in menus, scenes and a level's first tick too,
    // when the game's collision and mobys must not be asked.
    virtual bool playing() = 0;
    virtual bool may_fire() = 0;
    // True while he aims in first person.
    virtual bool aiming() = 0;
    // Where a shot leaves the gun (short of any wall in between) and its direction (a unit vector).
    // `offset` is in the gun's own axes.
    virtual bool muzzle(Vec offset, Vec& from, Vec& direction) = 0;
    // True in the states where shots follow the barrel, target or not.
    virtual bool gun_turns() = 0;
    // The targets in `cone` ahead of the gun, the best first, at most `most`.
    virtual std::vector<Candidate> targets(const Cone& cone, std::size_t most) = 0;
    // A crate or the like right in front of the gun, if there is one.
    virtual bool breakable_at_muzzle(Candidate& found) = 0;
    // Shows the player what is targeted, for this tick.
    virtual void mark(const std::vector<Candidate>& targets) = 0;
    // A volley left at `level` (from 0), `muzzle` being in the gun's own axes: its sparks and its sound.
    virtual void fired(std::size_t level, Vec muzzle) = 0;
    // True until the gun is back from its recoil.
    virtual bool recoiling() = 0;
    // The click of a gun with no ammo left.
    virtual void click() = 0;
    // Where the RYNOCIRATOR's missiles gather: `ahead` of the hero's chest and `up` above it.
    virtual Vec rally(float ahead, float up) = 0;
    // The hero's firing pose: started at each shot, held each tick the button stays down.
    virtual void start_firing_pose() = 0;
    virtual void hold_firing_pose() = 0;
};

// Registers it and answers its fire button from then on, adding its missiles to `missiles` and
// the RYNOCIRATOR's strikes to `strikes`. The references must outlive the framework's use of them,
// but for `assets`. Returns the framework's ORW_OK or ORW_E_* and writes its handle into `weapon`.
std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, const Assets& assets, Game& game,
                             Missiles& missiles, Strikes& strikes, std::uint32_t& weapon);

}  // namespace rac3::ry3no
