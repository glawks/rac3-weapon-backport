// SPDX-License-Identifier: GPL-3.0-or-later
// The Holo Shield Glove as the framework knows it, and its trigger: holo_glove_update (rac3-decomp's
// src/us/levels/shared/weapons/holo_glove_update.c). No engine calls here.
#pragma once

#include <cstddef>
#include <cstdint>

#include "custom-weapon-framework/service.h"
#include "shared/balance_mode.hpp"
#include "shared/vec.hpp"
#include "weapons/holo_shield/assets.hpp"
#include "weapons/holo_shield/balance.hpp"
#include "weapons/holo_shield/pace.hpp"

namespace rac3::holo_shield {

// Part of the players' saves: never change it.
constexpr const char* kId = "rac3-weapons/holo_shield";

const Balance& balance(BalanceMode mode);

// How the glove is described to the framework. It points into `assets`.
orw_weapon_desc describe(BalanceMode mode, const Assets& assets);

enum class Sign { Empty, Throw, Refused };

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
    // Where a shield leaves his hand. False when there is no glove to be found.
    virtual bool hand(Vec& from) = 0;
    virtual Vec place() = 0;  // the hero's
    virtual Vec aim() = 0;    // a unit vector
    // How many shields are out.
    virtual std::size_t out() = 0;
    // Marks where one would come down. False where it could not stand.
    virtual bool show_landing(Vec from, Vec velocity, float gravity) = 0;
    // His arm swings, and stops.
    virtual void swing() = 0;
    virtual void stop_swinging() = 0;
    // Takes a round. False when it cannot.
    virtual bool spend() = 0;
    virtual void throw_shield(Vec from, Vec velocity) = 0;
    virtual void sound(Sign sign, Vec from) = 0;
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
    void put_away() { m_doing = Doing::Waits, m_left = 0, m_good = true; }

private:
    enum class Doing { Waits, Swings, Recovers };

    Pace m_pace;
    Doing m_doing = Doing::Waits;
    int m_left = 0;   // ticks of what it does
    int m_aim_wait;   // in first person, until it may throw
    bool m_good = true;  // the last mark was where a shield can stand
};

// Registers it and answers its trigger from then on. `game` and `thrower` must outlive the framework's use of them.
// Returns the framework's ORW_OK or ORW_E_* and writes its handle into `weapon`.
std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, const Assets& assets, Game& game,
                             Thrower& thrower, std::uint32_t& weapon);

}  // namespace rac3::holo_shield
