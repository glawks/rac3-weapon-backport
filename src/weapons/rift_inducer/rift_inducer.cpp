// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/rift_inducer/rift_inducer.hpp"

#include <algorithm>

#include "weapons/rift_inducer/balance_rac2.hpp"
#include "weapons/rift_inducer/balance_rac3.hpp"

namespace rac3::rift_inducer {

namespace {
constexpr std::uint32_t kLancer = 30;  // the stock weapon whose hand pose it borrows

// Each tick in hand.
void on_trigger(void* user, const orw_trigger*) { static_cast<Game*>(user)->hide_stock_targeting(); }
}  // namespace

const Balance& balance(BalanceMode mode) {
    return mode == BalanceMode::Rac3 ? kRac3Balance : kRac2Balance;
}

orw_weapon_desc describe(BalanceMode mode) {
    const Balance& b = balance(mode);
    orw_weapon_desc d{};
    d.size = sizeof d;
    d.owner = "rac3-weapons";
    d.id = kId;
    d.name = "Rift Inducer";
    d.level_name[kLevels - 1] = "Rift Ripper";
    d.description = "Opens a black hole that swallows enemies.";
    d.look = kLancer;
    d.flags = ORW_FIRE_CUSTOM | ORW_FLAG_DRY_FIRE;
    d.max_ammo = b.max_ammo.front();
    d.starting_ammo = b.starting_ammo;
    d.level_count = kLevels;
    static_assert(kLevels <= ORW_MAX_LEVELS);
    std::transform(b.xp_points.begin(), b.xp_points.end(), d.level_xp,
                   [](std::uint32_t points) { return points * kXpUnitsPerPoint; });
    std::copy(b.max_ammo.begin(), b.max_ammo.end(), d.level_max_ammo);
    d.pickup_ammo = b.crate_ammo;
    // No price yet, so vendors do not sell it.
    return d;
}

std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, Game& game, std::uint32_t& weapon) {
    const orw_weapon_desc d = describe(mode);
    return framework.register_weapon(&d, on_trigger, &game, &weapon);
}

}  // namespace rac3::rift_inducer
