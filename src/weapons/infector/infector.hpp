// SPDX-License-Identifier: GPL-3.0-or-later
// The Infector as the framework knows it, and its trigger: infector_update and infector_v5_update (NTSC-U
// func_L01_003688E8 and func_L01_00389F58 in rac3-decomp). No engine calls here.
#pragma once

#include <cstddef>
#include <cstdint>

#include "custom-weapon-framework/service.h"
#include "shared/balance_mode.hpp"
#include "shared/targeting.hpp"
#include "weapons/infector/assets.hpp"
#include "weapons/infector/balance.hpp"
#include "weapons/infector/pace.hpp"

namespace rac3::infector {

// Part of the players' saves: never change it.
constexpr const char* kId = "rac3-weapons/infector";

// Where the shots leave, in the gun's own axes: infector_muzzle_offset with the two places infector_update gives it. V5's
// is where its glow comes out, which is an approximation: RAC3 takes a point on one of its joints.
constexpr Vec muzzle_of(std::size_t level) { return {0.0f, level == 0 ? -0.75f : level + 1 == kLevels ? -0.85f : -0.82f, 0.0f}; }

const Balance& balance(BalanceMode mode);

// How the Infector is described to the framework. It points into `assets`.
orw_weapon_desc describe(BalanceMode mode, const Assets& assets);

// The start of a throw from `from` that comes down at `to`, in units a tick.
Vec lob(Vec from, Vec to, const Pace& pace);

struct Muzzle {
    Vec from, along;           // the second is a unit vector
    bool turned_gun = false;   // he is in a state that turns the gun by itself
};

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
    // False when there is no gun to be found.
    virtual bool muzzle(std::size_t level, Muzzle& out) = 0;
    virtual Vec place() = 0;   // the hero's
    virtual Vec aim() = 0;     // a unit vector
    // Where the best enemy in `cone` stands.
    virtual bool target(Vec from, const Cone& cone, Vec& place) = 0;
    virtual void show_landing(Vec from, Vec velocity, float gravity) = 0;
    // Takes a round. False when it cannot.
    virtual bool spend() = 0;
    virtual void shoot(std::size_t level, Vec from, Vec along) = 0;
    virtual void throw_bomb(Vec from, Vec velocity) = 0;
    virtual void click(Vec from) = 0;
    virtual void hold_firing_pose() = 0;
};

struct Trigger {
    bool held = false, pressed = false;
    int ammo = 0;
    std::size_t level = 0;  // from 0
};

class Shooter {
public:
    explicit Shooter(bool pal) : m_pace{pal}, m_aim_wait(m_pace.ticks(40)) {}
    void tick(const Trigger& trigger, Game& game);
    bool last() const { return m_last; }  // it was V5's gun at the last tick

private:
    void ball(const Trigger& t, const Muzzle& muzzle, Game& game);
    void bomb(const Trigger& t, const Muzzle& muzzle, Game& game);

    Pace m_pace;
    int m_wait = 0, m_aim_wait;
    bool m_clicks = true, m_last = false;
};

// Registers it and answers its trigger from then on. `game` and `shooter` must outlive the framework's use of them.
// Returns the framework's ORW_OK or ORW_E_* and writes its handle into `weapon`.
std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, const Assets& assets, Game& game,
                             Shooter& shooter, std::uint32_t& weapon);

}  // namespace rac3::infector
