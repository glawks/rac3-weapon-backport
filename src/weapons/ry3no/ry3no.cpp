// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/ry3no/ry3no.hpp"

#include <algorithm>

#include "weapons/ry3no/balance_rac2.hpp"
#include "weapons/ry3no/balance_rac3.hpp"
#include "weapons/ry3no/volley.hpp"

namespace rac3::ry3no {

namespace {
constexpr std::uint32_t kLancer = 30;  // the stock weapon whose hand pose it borrows

// ryno_missile_update hits what it meets and splashes a tenth of that. From V2 on (func_L01_003DDDA8)
// the splash is all there is.
Warhead warhead(const Balance& b, std::uint32_t weapon, std::size_t level) {
    const bool first = level == 0;
    return {weapon, first ? b.damage[level] : 0.0f, first ? b.first_splash : b.damage[level], kVolleys[level].reach};
}

struct State {
    const orw_service_v1* framework = nullptr;
    const Balance* balance = nullptr;
    Game* game = nullptr;
    Missiles* missiles = nullptr;
    float wait = 0.0f;  // seconds until the next volley
};
State g_state;

// Each tick in hand. As ryno_update does: a volley whenever the button is down, the wait is over,
// the hero may fire and there is ammo, one round for the whole volley, then the wait of the level it has now.
void on_trigger(void* user, const orw_trigger* t) {
    State& s = *static_cast<State*>(user);
    // Half a tick of slack: added-up ticks are never exactly a second.
    if (s.wait > t->tick_seconds * 0.5f) s.wait -= t->tick_seconds;
    if (!t->held || !s.game->may_fire()) return;
    if (s.wait <= t->tick_seconds * 0.5f && s.framework->shoot(t->weapon) == ORW_OK) {
        const std::size_t level = std::clamp<std::size_t>(t->level, 1, kLevels) - 1;
        s.wait = s.balance->seconds_between_shots[level];
        s.game->start_firing_pose();
        Vec from, direction;
        if (s.game->muzzle(kMuzzle, from, direction)) {
            const Warhead w = warhead(*s.balance, t->weapon, level);
            for (int i = 0; i < kVolleys[level].missiles; ++i) {
                s.missiles->launch(kVolleys[level].kind, w, from, direction);
            }
        }
    }
    s.game->hold_firing_pose();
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

std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, Game& game, Missiles& missiles,
                             std::uint32_t& weapon) {
    const orw_weapon_desc d = describe(mode);
    g_state = State{&framework, &balance(mode), &game, &missiles, 0.0f};
    return framework.register_weapon(&d, on_trigger, &g_state, &weapon);
}

}  // namespace rac3::ry3no
