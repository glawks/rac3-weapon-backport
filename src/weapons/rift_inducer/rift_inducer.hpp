// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

#include "custom-weapon-framework/service.h"
#include "shared/balance_mode.hpp"
#include "weapons/rift_inducer/balance.hpp"

namespace rac3::rift_inducer {

// Part of the players' saves: never change it.
constexpr const char* kId = "rac3-weapons/rift-inducer";

const Balance& balance(BalanceMode mode);

// How the Rift Inducer is described to the framework. Its strings are constants.
orw_weapon_desc describe(BalanceMode mode);

// What it needs of the game, so that tests can stand in for it.
class Game {
public:
    virtual ~Game() = default;
    // Keeps the stock gun it borrows the look of from marking targets, for this tick.
    virtual void hide_stock_targeting() = 0;
};

// Registers it and answers its trigger from then on. It does not fire yet. `game` must outlive the
// framework's use of it. Returns the framework's ORW_OK or ORW_E_* and writes its handle into `weapon`.
std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, Game& game, std::uint32_t& weapon);

}  // namespace rac3::rift_inducer
