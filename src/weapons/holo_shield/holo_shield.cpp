// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/holo_shield/holo_shield.hpp"

#include <algorithm>

#include "shared/landing.hpp"
#include "shared/page_group.hpp"
#include "weapons/holo_shield/balance_rac2.hpp"
#include "weapons/holo_shield/balance_rac3.hpp"
#include "weapons/holo_shield/shields.hpp"

namespace rac3::holo_shield {

namespace {
// The stock weapon underneath. The framework lends only the Lancer's look and the Gravity Bomb's, as the game has those two in
// every level. Game::hold_as_a_glove then has him hold and throw as with RAC2's gloves.
constexpr std::uint32_t kLancer = 30;

// The throw, in units and seconds.
constexpr float kFar = 5.0f, kFarAiming = 8.0f, kSpeed = 15.0f, kMostSpeed = 20.0f;

struct State {
    Game* game = nullptr;
    Thrower* thrower = nullptr;
};
State g_state;

// Each tick in hand.
void on_trigger(void* user, const orw_trigger* t) {
    const State& s = *static_cast<const State*>(user);
    if (!s.game->playing()) return;
    s.game->hide_stock_targeting();
    s.game->hold_as_a_glove();
    const std::size_t level = std::clamp<std::size_t>(t->level, 1, kLevels) - 1;
    s.thrower->tick({t->pressed != 0, t->ammo, level}, *s.game);
}
}  // namespace

void Thrower::tick(const Trigger& t, Game& game) {
    const bool aiming = game.aiming();
    if (!aiming) {
        m_aim_wait = m_pace.ticks(40);
    } else if (m_aim_wait > 0) {
        --m_aim_wait;
    }
    Vec from;
    if (!game.hand(from)) return;
    const float gravity = m_pace.gravity(kShieldGravity), most = m_pace.a_tick(kMostSpeed);
    Vec velocity = lob(from, game.place() + game.aim() * (aiming ? kFarAiming : kFar), m_pace.a_tick(kSpeed), gravity);

    const bool room = game.out() < kMostShields;
    switch (m_doing) {
    case Doing::Waits:
        if (!t.pressed || !game.may_fire() || (aiming && m_aim_wait > 0)) break;
        if (!room || !m_good) {
            game.sound(Sign::Refused, from);
        } else if (game.spend()) {
            game.sound(Sign::Throw, from);
            game.swing();
            m_doing = Doing::Swings, m_left = m_pace.ticks(20);
        } else {
            game.sound(Sign::Empty, from);
        }
        break;
    case Doing::Swings:
        game.hold_firing_pose();
        if (--m_left > 0) break;
        if (length(velocity) > most) velocity = unit(velocity) * most;
        game.throw_shield(from, velocity);
        game.stop_swinging();
        m_doing = Doing::Recovers, m_left = m_pace.ticks(60);
        break;
    case Doing::Recovers:
        if (--m_left <= 0) m_doing = Doing::Waits;
        break;
    }
    if (m_doing != Doing::Recovers && game.out() < kMostShields) m_good = game.show_landing(from, velocity, gravity);
}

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
    d.name = "Holo Shield Glove";
    d.level_name[kLevels - 1] = "Ultrashield Launcher";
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
    // Both games put a glove's own axes on the hand's, so it needs no turn and no offset.
    d.model_source = assets.gloves.front().mesh.c_str();
    d.model_scale = assets.gloves.front().scale;
    for (std::size_t level = 1; level < kLevels; ++level) {
        d.level_model_source[level] = assets.gloves[level].mesh.c_str();
        d.level_model_scale[level] = assets.gloves[level].scale;
    }
    d.price = b.price;
    d.ammo_price = b.ammo_price;
    d.vendor_planet = b.vendor_planet;
    // The vendor's preview, turned as the guns' are: the glove's top is at +z already, where theirs is at +x.
    d.menu_model_source = assets.gloves.front().mesh.c_str();
    d.menu_model_scale = assets.gloves.front().scale;
    d.menu_model_rotation[2] = -45.0f;
    return d;
}

std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, const Assets& assets, Game& game,
                             Thrower& thrower, std::uint32_t& weapon) {
    const orw_weapon_desc d = describe(mode, assets);
    g_state = State{&game, &thrower};
    return framework.register_weapon(&d, on_trigger, &g_state, &weapon);
}

}  // namespace rac3::holo_shield
