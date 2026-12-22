// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/ry3no/ry3no.hpp"

#include <algorithm>

#include "weapons/ry3no/balance_rac2.hpp"
#include "weapons/ry3no/balance_rac3.hpp"

namespace rac3::ry3no {

namespace {
constexpr std::uint32_t kLancer = 30;  // the stock weapon whose hand pose it borrows
}

const Balance& balance(BalanceMode mode) {
    return mode == BalanceMode::Rac3 ? kRac3Balance : kRac2Balance;
}

orw_weapon_desc describe(BalanceMode mode) {
    const Balance& b = balance(mode);
    orw_weapon_desc d{};
    d.size = sizeof d;
    d.owner = "rac3-weapons";
    d.id = kId;
    d.name = "RY3NO";
    d.description = "Fires a volley of homing missiles.";
    d.look = kLancer;
    d.flags = ORW_FIRE_CUSTOM | ORW_FLAG_DRY_FIRE;
    d.cooldown_seconds = b.seconds_between_shots;
    d.max_ammo = b.max_ammo.front();
    d.starting_ammo = b.starting_ammo;
    d.level_count = kLevels;
    std::transform(b.xp_points.begin(), b.xp_points.end(), d.level_xp,
                   [](std::uint32_t points) { return points * kXpUnitsPerPoint; });
    std::copy(b.max_ammo.begin(), b.max_ammo.end(), d.level_max_ammo);
    d.pickup_ammo = b.crate_ammo;
    // No price yet, so vendors do not sell it.
    return d;
}

std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, std::uint32_t& weapon) {
    const orw_weapon_desc d = describe(mode);
    // No trigger yet: the framework stops the stock gun's fire, so the button does nothing.
    return framework.register_weapon(&d, nullptr, nullptr, &weapon);
}

}  // namespace rac3::ry3no
