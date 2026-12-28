// SPDX-License-Identifier: GPL-3.0-or-later
// The Nitro Launcher as the framework knows it, its trigger and its throw: nitro_update, nitro_v5_update,
// nitro_arc and throw_landing_find (NTSC-U func_L01_0036E360, func_L01_003893E8, func_L01_004C3E68 and
// PAL func_L01_0036FA50). No engine calls here.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

#include "custom-weapon-framework/service.h"
#include "shared/balance_mode.hpp"
#include "shared/targeting.hpp"
#include "weapons/nitro_launcher/assets.hpp"
#include "weapons/nitro_launcher/balance.hpp"
#include "weapons/nitro_launcher/charges.hpp"

namespace rac3::nitro_launcher {

// Part of the players' saves: never change it.
constexpr const char* kId = "rac3-weapons/nitro_launcher";

// Where a charge leaves the two guns, in their own axes: their point 0 (docs/nitro_launcher/NITRO_LAUNCHER_RAC3_VALUES.md).
constexpr Vec kMuzzle = {0.1790f, -0.8164f, -0.0140f}, kLastMuzzle = {0.1806f, -0.9932f, 0.0053f};
constexpr Vec muzzle_of(std::size_t level) { return level + 1 == kLevels ? kLastMuzzle : kMuzzle; }

const Balance& balance(BalanceMode mode);

// How the Nitro Launcher is described to the framework. It points into `assets`.
orw_weapon_desc describe(BalanceMode mode, const Assets& assets);

// gun_aim_target with the Nitro Launcher's limits: within 11.1 of the gun and 22.5 degrees to either side of `aim`,
// rather what lies straight ahead than what is near. The best that is in `sees`; null for none.
const Candidate* pick_target(Vec from, Vec aim, const std::vector<Candidate>& enemies,
                             const std::function<bool(const Candidate&)>& sees);

// The start of a throw from `from` that comes down at `to`, in units a step.
Vec lob(Vec from, Vec to);

// Where a charge so thrown would land, short of 3,000 steps and of 20 above or below: `at` a little nearer to the eye,
// and the way out of the ground there. False for nowhere.
bool find_landing(Vec from, Vec velocity, float gravity, Vec eye, const std::function<bool(Vec, Vec, Contact&)>& shot, Vec& at,
                  Vec& normal);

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
    // Where a charge leaves the gun, short of any wall.
    virtual bool muzzle(Vec offset, Vec& from) = 0;
    // Where he stands, the way he aims, and his left side.
    virtual Vec place() = 0;
    virtual Vec aim() = 0;
    virtual Vec side() = 0;
    // Where the best enemy for a throw from `from` stands. False for none.
    virtual bool target(Vec from, Vec& place) = 0;
    // Shows for this tick where a charge that starts so would land.
    virtual void show_landing(Vec from, Vec velocity, float gravity) = 0;
    // A charge left at `level` (from 0).
    virtual void fired(std::size_t level) = 0;
    // The click of a gun with no ammo left, V5's or the other.
    virtual void click(bool last) = 0;
    virtual void start_firing_pose() = 0;
    virtual void hold_firing_pose() = 0;
};

// Registers it and answers its trigger from then on: its charges go into `charges`. `game` and `charges` must
// outlive the framework's use of them. Returns the framework's ORW_OK or ORW_E_* and writes its handle into `weapon`.
std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, const Assets& assets, Game& game,
                             Charges& charges, std::uint32_t& weapon);

}  // namespace rac3::nitro_launcher
