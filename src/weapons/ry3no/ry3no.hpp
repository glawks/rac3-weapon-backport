// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

#include "custom-weapon-framework/service.h"
#include "shared/balance_mode.hpp"
#include "weapons/ry3no/balance.hpp"

namespace rac3::ry3no {

// Part of the players' saves: never change it.
constexpr const char* kId = "rac3-weapons/ry3no";

const Balance& balance(BalanceMode mode);

// How the RY3NO is described to the framework. Its strings are constants.
orw_weapon_desc describe(BalanceMode mode);

// Whether the hero may fire a gun now.
using MayFire = bool (*)();

// Registers it and answers its fire button from then on. Returns the framework's ORW_OK or ORW_E_* and writes its handle into `weapon`.
std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, MayFire may_fire,
                             std::uint32_t& weapon);

}  // namespace rac3::ry3no
