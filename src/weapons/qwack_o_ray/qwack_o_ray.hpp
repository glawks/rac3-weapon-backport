// SPDX-License-Identifier: GPL-3.0-or-later
// The Qwack-O-Ray as the framework sees it, and its trigger. RAC3 calls its V5 the Qwack-O-Blitzer.
#pragma once

#include <cstdint>

#include "custom-weapon-framework/service.h"
#include "shared/balance_mode.hpp"
#include "weapons/qwack_o_ray/assets.hpp"
#include "weapons/qwack_o_ray/balance.hpp"
#include "weapons/qwack_o_ray/beam.hpp"

namespace rac3::qwack_o_ray {

constexpr const char* kId = "rac3-weapons/qwack_o_ray";  // in saves: never change it

const Balance& balance(BalanceMode mode);

// The weapon's description. It points into `assets`, which must outlive its use.
orw_weapon_desc describe(BalanceMode mode, const Assets& assets);

// Registers it and answers its trigger from then on. `game` and `beam` must outlive the framework's use of them.
// Returns the framework's ORW_OK or ORW_E_* and writes its handle into `weapon`.
std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, const Assets& assets, Game& game, Beam& beam,
                             std::uint32_t& weapon);

}  // namespace rac3::qwack_o_ray
