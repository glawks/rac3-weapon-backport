// SPDX-License-Identifier: GPL-3.0-or-later
// The Plasma Whip as the framework knows it, and its button: the first half of plasma_whip_update (NTSC-U
// func_L01_00356110 in rac3-decomp), and hero_attack_buttons for one swing after the other. No engine calls here.
#pragma once

#include <cstddef>
#include <cstdint>

#include "custom-weapon-framework/service.h"
#include "shared/balance_mode.hpp"
#include "weapons/plasma_whip/assets.hpp"
#include "weapons/plasma_whip/balance.hpp"
#include "weapons/plasma_whip/pace.hpp"
#include "weapons/plasma_whip/stance.hpp"

namespace rac3::plasma_whip {

// Part of the players' saves: never change it.
constexpr const char* kId = "rac3-weapons/plasma_whip";

const Balance& balance(BalanceMode mode);

// How the Plasma Whip is described to the framework. It points into `assets`.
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
    virtual Stance stance() = 0;
    // Whether the handle is on its way out or back.
    virtual bool thrown() = 0;
    // Takes a round. False when it cannot.
    virtual bool spend() = 0;
    // kCombo or kSlam: has him strike as with the wrench.
    virtual void strike(State how) = 0;
    // Throws the handle the way his body faces, or the way he looks.
    virtual void toss(bool looking) = 0;
    virtual void swish(std::size_t level) = 0;
    virtual void click() = 0;
};

struct Trigger {
    bool pressed = false;
    int ammo = 0;
    std::size_t level = 0;  // from 0
};

class Handler {
public:
    explicit Handler(bool pal) : m_pace{pal} {}
    void tick(const Trigger& trigger, Game& game);

private:
    void attack(const Stance& s, Game& game);
    void follow_up(const Stance& s, Game& game);

    Pace m_pace;
    int m_since_press = kLong, m_quiet = 0;
    static constexpr int kLong = 1000;
};

// Registers it and answers its trigger from then on. `game` and `handler` must outlive the framework's use of them.
// Returns the framework's ORW_OK or ORW_E_* and writes its handle into `weapon`.
std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, const Assets& assets, Game& game,
                             Handler& handler, std::uint32_t& weapon);

}  // namespace rac3::plasma_whip
