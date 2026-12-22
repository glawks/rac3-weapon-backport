// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/ry3no/ry3no.hpp"

#include <algorithm>

#include "weapons/ry3no/balance_rac2.hpp"
#include "weapons/ry3no/balance_rac3.hpp"

namespace rac3::ry3no {

namespace {
constexpr std::uint32_t kLancer = 30;  // the stock weapon whose hand pose it borrows

struct State {
    const orw_service_v1* framework = nullptr;
    const Balance* balance = nullptr;
    MayFire may_fire = nullptr;
    float wait = 0.0f;  // seconds until the next volley
};
State g_state;

// Each tick in hand. As ryno_update does: a volley whenever the button is down, the wait is over,
// the hero may fire and there is ammo, one round for the whole volley, then the wait of the level it has now.
void on_trigger(void* user, const orw_trigger* t) {
    State& s = *static_cast<State*>(user);
    // Half a tick of slack: added-up ticks are never exactly a second.
    if (s.wait > t->tick_seconds * 0.5f) s.wait -= t->tick_seconds;
    if (s.wait > t->tick_seconds * 0.5f || !t->held || !s.may_fire()) return;
    if (s.framework->shoot(t->weapon) != ORW_OK) return;  // no ammo left
    s.wait = s.balance->seconds_between_shots[std::min<std::size_t>(t->level, kLevels) - 1];
}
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
    d.name = "RY3NO";
    d.description = "Fires a volley of homing missiles.";
    d.look = kLancer;
    d.flags = ORW_FIRE_CUSTOM | ORW_FLAG_DRY_FIRE;
    d.cooldown_seconds = 0.0f;  // on_trigger keeps the rate: it changes with the level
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

std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, MayFire may_fire,
                             std::uint32_t& weapon) {
    const orw_weapon_desc d = describe(mode);
    g_state = State{&framework, &balance(mode), may_fire, 0.0f};
    return framework.register_weapon(&d, on_trigger, &g_state, &weapon);
}

}  // namespace rac3::ry3no
