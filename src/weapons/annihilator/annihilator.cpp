// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/annihilator/annihilator.hpp"

#include <algorithm>

#include "shared/page_group.hpp"
#include "weapons/annihilator/balance_rac2.hpp"
#include "weapons/annihilator/balance_rac3.hpp"

namespace rac3::annihilator {

namespace {
constexpr std::uint32_t kLancer = 30;  // the stock weapon whose hand pose it borrows
// 1.7 a second (the weapon table), which the wait makes whole ticks of: 36 on NTSC-U and 30 on PAL.
constexpr float kSecondsBetweenShots = 0.6f;
constexpr float kAimDelay = 2.0f / 3.0f;  // once in first person: 40 ticks of 60 a second
constexpr int kLockTicks = 5;             // to lock on to a target, and to lose it
// gun_aim_target's: up or down at the gun and at the range's end, and sideways the first at both.
constexpr Cone kCone = {30.0f, 0.31415927f, 0.29670596f}, kSight = {30.0f, 0.06981317f, 0.06981317f};

bool same(Target a, Target b) { return a.slot == b.slot && a.identity == b.identity; }

struct State {
    const orw_service_v1* framework = nullptr;
    Game* game = nullptr;
    Shots* shots = nullptr;
    float wait = 0.0f;           // seconds until the next rocket
    float aim_wait = kAimDelay;  // seconds in first person until he may fire
    bool fired = false;          // since it last clicked
    bool aimed = false;          // in first person at the last tick
    Target locked, last;         // `last`: the best one of the tick before
    int lock_wait = kLockTicks, lose_wait = kLockTicks;

    void unlock() { locked = {}, lock_wait = kLockTicks; }
};
State g_state;

// Finds the target, and marks it once it is locked on to.
void look(State& s) {
    const bool aiming = s.game->aiming();
    if (aiming && !s.aimed) s.unlock();
    s.aimed = aiming;
    Candidate best;
    if (!s.game->target(aiming ? kSight : kCone, best)) best = {};
    if (s.locked) {
        Vec aim;
        if (s.game->gun_turns() || !s.game->holds(s.locked, aim)) {
            s.unlock();
        } else if (!same(best.target, s.locked)) {
            if (--s.lose_wait <= 0) s.unlock();
        } else {
            s.lose_wait = kLockTicks;
            if (!aiming) s.game->mark(best);
        }
    } else if (same(best.target, s.last)) {
        if (--s.lock_wait <= 0) s.locked = best.target, s.lose_wait = kLockTicks;
    } else {
        s.lock_wait = kLockTicks;
    }
    s.last = best.target;
}

// annihilator_fire: a rocket never turns, so it goes to where its target is now.
void shoot(State& s, std::size_t level) {
    Vec from, direction, aim;
    if (!s.game->muzzle(kMuzzle, from, direction)) return;
    if (!s.game->gun_turns() && !s.game->aiming()) {
        Candidate obstacle;
        if (s.locked && s.game->holds(s.locked, aim)) {
            direction = unit(aim - from, direction);
        } else if (s.game->breakable_at_muzzle(obstacle)) {
            direction = unit(obstacle.aim - from, direction);
        } else {
            direction = s.game->forward();
        }
    }
    s.shots->fire(level, from, direction);
}

// Each tick in hand. As in RAC3 it goes on firing while the button is down.
void on_trigger(void* user, const orw_trigger* t) {
    State& s = *static_cast<State*>(user);
    if (!s.game->playing()) return;
    s.game->hide_stock_targeting();
    // Half a tick of slack: added-up ticks are never exactly the whole.
    const float slack = t->tick_seconds * 0.5f;
    if (s.wait > slack) s.wait -= t->tick_seconds;
    if (!s.game->aiming()) {
        s.aim_wait = kAimDelay;
    } else if (s.aim_wait > slack) {
        s.aim_wait -= t->tick_seconds;
    }
    look(s);
    if (!t->held || !s.game->may_fire()) return;
    const std::size_t level = std::clamp<std::size_t>(t->level, 1, kLevels) - 1;
    const bool last = level + 1 == kLevels, ready = !s.game->aiming() || s.aim_wait <= slack;
    if (ready && s.wait <= slack && !s.game->recoiling()) {
        if (t->ammo > 0 && s.framework->shoot(t->weapon) == ORW_OK) {
            s.wait = kSecondsBetweenShots;
            s.fired = true;
            s.game->start_firing_pose();
            shoot(s, level);
            s.game->fired(level);
        } else if (t->ammo <= 0 && (t->pressed || s.fired)) {
            // Once at each press, and once when the button is still down after the last rocket.
            s.game->click(last);
            s.fired = false;
        }
    }
    s.game->hold_firing_pose();
}
}  // namespace

const Balance& balance(BalanceMode mode) {
    return mode == BalanceMode::Rac3 ? kRac3Balance : kRac2Balance;
}

orw_weapon_desc describe(BalanceMode mode, const Assets& assets) {
    const Balance& b = balance(mode);
    orw_weapon_desc d{};
    d.size = sizeof d;
    d.owner = "rac3-weapons";
    d.page_group = kPageGroup;
    d.id = kId;
    d.name = "Annihilator";
    d.level_name[kLevels - 1] = "Decimator";
    d.description = assets.description.c_str();
    if (!assets.icon.empty()) d.icon_picture = assets.icon.c_str();
    static_assert(kLevels <= ORW_MAX_LEVELS);
    for (std::size_t level = 0; level < assets.menu_pictures.size() && level < kLevels; ++level) {
        d.level_menu_picture[level] = assets.menu_pictures[level].c_str();
    }
    d.look = kLancer;
    d.flags = ORW_FIRE_CUSTOM | ORW_FLAG_DRY_FIRE;
    d.max_ammo = b.max_ammo.front();
    d.starting_ammo = b.starting_ammo;
    d.level_count = kLevels;
    std::transform(b.xp_points.begin(), b.xp_points.end(), d.level_xp,
                   [](std::uint32_t points) { return points * kXpUnitsPerPoint; });
    d.xp_scale = b.xp_scale;
    std::copy(b.max_ammo.begin(), b.max_ammo.end(), d.level_max_ammo);
    d.pickup_ammo = b.crate_ammo;
    // Both games put a gun's own axes on the hand's, so it needs no turn and no offset.
    for (std::size_t level = 0; level < assets.guns.size() && level < kLevels; ++level) {
        if (assets.guns[level].model.empty()) continue;
        d.level_model_source[level] = assets.guns[level].model.c_str();
        d.level_model_scale[level] = assets.guns[level].scale;
    }
    d.price = b.price;
    d.ammo_price = b.ammo_price;
    d.vendor_planet = b.vendor_planet;
    // The vendor's preview, turned as the other guns' are: RAC3's guns share their axes.
    if (!assets.guns.empty() && !assets.guns[0].whole.empty()) {
        d.menu_model_source = assets.guns[0].whole.c_str();
        d.menu_model_scale = assets.guns[0].scale;
        d.menu_model_rotation[0] = -45.0f;
        d.menu_model_rotation[1] = -90.0f;
    }
    return d;
}

std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, const Assets& assets, Game& game,
                             Shots& shots, std::uint32_t& weapon) {
    const orw_weapon_desc d = describe(mode, assets);
    shots.use(balance(mode));
    g_state = State{};
    g_state.framework = &framework, g_state.game = &game, g_state.shots = &shots;
    return framework.register_weapon(&d, on_trigger, &g_state, &weapon);
}

}  // namespace rac3::annihilator
