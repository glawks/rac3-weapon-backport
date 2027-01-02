// SPDX-License-Identifier: GPL-3.0-or-later
// The Agents of Doom as the framework knows them, and their glove's trigger: agents_glove_update (rac3-decomp's
// src/us/levels/shared/render/agents_glove_update.c). No engine calls here.
#pragma once

#include <cstddef>
#include <cstdint>

#include "custom-weapon-framework/service.h"
#include "shared/balance_mode.hpp"
#include "shared/vec.hpp"
#include "weapons/agents_of_doom/assets.hpp"
#include "weapons/agents_of_doom/balance.hpp"
#include "weapons/agents_of_doom/pace.hpp"

namespace rac3::agents_of_doom {

// Part of the players' saves: never change it.
constexpr const char* kId = "rac3-weapons/agents_of_doom";

const Balance& balance(BalanceMode mode);

// How the glove is described to the framework. It points into `assets`.
orw_weapon_desc describe(BalanceMode mode, const Assets& assets);

// What it needs of the game besides Field, so that tests can stand in for it.
class Game {
public:
    virtual ~Game() = default;
    // Whether the level is being played. The trigger comes in menus, scenes and a level's first tick too,
    // when the game's collision and mobys must not be asked.
    virtual bool playing() = 0;
    // For this tick: the stock gun it borrows the look of picks no target, and he holds it as a glove.
    virtual void hide_stock_targeting() = 0;
    virtual void hold_as_a_glove() = 0;
    // The swing goes on, which the stock gun would end as its own shot.
    virtual void hold_firing_pose() = 0;
    // Whether the hero is in a state where guns fire.
    virtual bool may_fire() = 0;
    // Whether he aims in first person.
    virtual bool aiming() = 0;
    // Where a pod leaves his hand. False when there is no glove to be found.
    virtual bool hand(Vec& from) = 0;
    virtual Vec place() = 0;  // the hero's
    virtual Vec aim() = 0;    // a unit vector
    // How many agents are out.
    virtual std::size_t out() = 0;
    virtual void show_landing(Vec from, Vec velocity, float gravity) = 0;
    // His arm swings, and stops.
    virtual void swing() = 0;
    virtual void stop_swinging() = 0;
    // Takes a round. False when it cannot.
    virtual bool spend() = 0;
    // V4 and V5: an agent for each free place beside him. False when there is none.
    virtual bool deploy(std::size_t level) = 0;
    virtual void throw_pod(Vec from, Vec velocity) = 0;
    virtual void click(Vec from) = 0;
};

struct Trigger {
    bool pressed = false;
    int ammo = 0;
    std::size_t level = 0;  // from 0
};

class Thrower {
public:
    explicit Thrower(Pace pace) : m_pace(pace), m_aim_wait(pace.ticks(40)) {}
    void tick(const Trigger& trigger, Game& game);
    // The glove is not in hand: a swing that has begun throws nothing.
    void put_away() { m_doing = Doing::Waits, m_left = m_wait = 0; }

private:
    enum class Doing { Waits, Swings, Recovers };

    void let_go(const Trigger& t, Vec from, Vec velocity, Game& game);

    Pace m_pace;
    Doing m_doing = Doing::Waits;
    int m_left = 0;   // ticks of what it does
    int m_wait = 0;   // until the next throw may begin
    int m_aim_wait;
};

// Registers it and answers its trigger from then on. `game` and `thrower` must outlive the framework's use of them.
// Returns the framework's ORW_OK or ORW_E_* and writes its handle into `weapon`.
std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, const Assets& assets, Game& game,
                             Thrower& thrower, std::uint32_t& weapon);

}  // namespace rac3::agents_of_doom
