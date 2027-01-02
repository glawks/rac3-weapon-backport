// SPDX-License-Identifier: GPL-3.0-or-later
// The Suck Cannon as the framework knows it, and its trigger: suck_cannon_update (PAL func_L01_00362758 and NTSC-U
// func_L01_003619C8 in rac3-decomp). No engine calls here.
#pragma once

#include <cstddef>
#include <cstdint>

#include "custom-weapon-framework/service.h"
#include "shared/balance_mode.hpp"
#include "shared/targeting.hpp"
#include "weapons/suck_cannon/assets.hpp"
#include "weapons/suck_cannon/balance.hpp"
#include "weapons/suck_cannon/pace.hpp"

namespace rac3::suck_cannon {

// Part of the players' saves: never change it.
constexpr const char* kId = "rac3-weapons/suck_cannon";

// Where the vortex starts and the shots leave, in the gun's own axes: the joint each class's first point is on.
constexpr Vec muzzle_of(std::size_t level) { return level + 1 == kLevels ? Vec{0.0f, -0.6735f, -0.0318f} : Vec{0.0f, -0.5687f, -0.0269f}; }
// Whom a shot goes to.
constexpr Cone kCone = {35.0f, 0.610865235f, 0.122173049f, false, 0.785398185f, 0.139626339f};
// In first person, only what is in the middle of the view: a cosine of 0.98.
constexpr Cone kSight = {35.0f, 0.2f, 0.2f};

const Balance& balance(BalanceMode mode);

// How the Suck Cannon is described to the framework. It points into `assets`.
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
    // What is inside, and whether anything is on its way.
    virtual std::size_t held() = 0;
    virtual bool reeling() = 0;
    // A tick of sucking. `grabs`: it looks for something to take.
    virtual void suck(bool first, bool draws_bolts, bool grabs) = 0;
    // A tick ready to shoot: marks whom the next shot goes to.
    virtual void aim() = 0;
    // Shoots what went in first. False when it cannot.
    virtual bool shoot() = 0;
};

struct Trigger {
    bool held = false;
    std::size_t level = 0;  // from 0
};

// Holding fire sucks. Once fire is let go with something inside, and nothing on its way, the next press shoots, until it
// is empty.
class Handler {
public:
    explicit Handler(bool pal) : m_pace{pal} {}
    void tick(const Trigger& trigger, Game& game);
    bool shooting() const { return m_shooting; }
    // Out of his hand.
    void put_away() { m_sucked = 0, m_shooting = false; }

private:
    Pace m_pace;
    bool m_shooting = false;
    int m_sucked = 0;  // ticks of this suck
    int m_wait = 0, m_ticks = 0;
};

// Registers it and answers its trigger from then on. `game` and `handler` must outlive the framework's use of them.
// Returns the framework's ORW_OK or ORW_E_* and writes its handle into `weapon`.
std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, const Assets& assets, Game& game,
                             Handler& handler, std::uint32_t& weapon);

}  // namespace rac3::suck_cannon
