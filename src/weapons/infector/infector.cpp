// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/infector/infector.hpp"

#include <algorithm>
#include <cmath>

#include "shared/page_group.hpp"
#include "weapons/infector/balance_rac2.hpp"
#include "weapons/infector/balance_rac3.hpp"

namespace rac3::infector {

namespace {
constexpr std::uint32_t kLancer = 30;  // the stock weapon whose hand pose it borrows
constexpr float kDegree = 0.017453292f;

// V5's throw, in units and seconds: how far without a target, and how fast.
constexpr float kFarthest = 12.0f, kSpeed = 15.0f, kThrowGravity = 12.0f;
constexpr float kFastest = 30.0f, kFast = 22.0f, kFromBarrel = 14.5f;
constexpr float kShotsPerSecond = 0.7f;

struct State {
    Game* game = nullptr;
    Shooter* shooter = nullptr;
};
State g_state;

// gun_aim_target's cone for V5's throw, as infector_v5_update calls it. Without the lock-on mod.
constexpr Cone throw_cone() {
    Cone c{};
    c.range = 11.1f;
    c.near = c.far = 22.5f * kDegree;
    c.near_up = c.far_up = 45.0f * kDegree;
    return c;
}

// Each tick in hand.
void on_trigger(void* user, const orw_trigger* t) {
    const State& s = *static_cast<const State*>(user);
    if (!s.game->playing()) return;
    s.game->hide_stock_targeting();
    const std::size_t level = std::clamp<std::size_t>(t->level, 1, kLevels) - 1;
    s.shooter->tick({t->held != 0, t->pressed != 0, t->ammo, level}, *s.game);
}
}  // namespace

Vec lob(Vec from, Vec to, const Pace& pace) {
    const float speed = pace.a_tick(kSpeed), falls = pace.a_tick(pace.a_tick(kThrowGravity));
    const Vec way = to - from, flat = {way.x, way.y, 0.0f};
    // At least a tick, for a target right above or below the gun.
    const float ticks = std::max(length(flat) / speed, 1.0f);
    Vec velocity = unit(flat) * speed;
    velocity.z = (way.z + falls * ticks * ticks * 0.5f) / ticks;
    return velocity;
}

void Shooter::tick(const Trigger& t, Game& game) {
    m_last = t.level + 1 == kLevels;
    if (m_wait > 0) --m_wait;
    if (!game.aiming()) {
        m_aim_wait = m_pace.ticks(40);
    } else if (m_aim_wait > 0) {
        --m_aim_wait;
    }
    Muzzle muzzle;
    if (!game.muzzle(t.level, muzzle)) return;
    if (m_last) {
        bomb(t, muzzle, game);
    } else {
        ball(t, muzzle, game);
    }
}

// infector_update: a shot at each press. Aiming in first person it goes on while fire is held.
void Shooter::ball(const Trigger& t, const Muzzle& muzzle, Game& game) {
    if (!(t.pressed || (t.held && game.aiming())) || !game.may_fire() || m_wait > 0) return;
    if (t.ammo > 0 && game.spend()) {
        m_clicks = true;
        m_wait = m_pace.ticks(45);
        game.shoot(t.level, muzzle.from, muzzle.along);
    } else if (t.pressed || m_clicks) {
        m_clicks = false;
        game.click(muzzle.from);
    }
}

// infector_v5_update.
void Shooter::bomb(const Trigger& t, const Muzzle& muzzle, Game& game) {
    const bool aiming = game.aiming();
    Vec to;
    if (aiming || !game.target(muzzle.from, throw_cone(), to)) to = game.place() + game.aim() * kFarthest;
    Vec velocity = muzzle.turned_gun ? muzzle.along * m_pace.a_tick(kFromBarrel) : lob(muzzle.from, to, m_pace);
    if (t.ammo > 0) game.show_landing(muzzle.from, velocity, m_pace.gravity(kThrowGravity / 3600.0f));
    if (!t.held || !game.may_fire()) return;
    if (m_wait <= 0 && (!aiming || m_aim_wait <= 0)) {
        if (t.ammo > 0 && game.spend()) {
            m_clicks = true;
            m_wait = static_cast<int>(std::ceil((m_pace.pal ? 50.0f : 60.0f) / kShotsPerSecond));
            if (length(velocity) > m_pace.a_tick(kFastest)) velocity = unit(velocity) * m_pace.a_tick(kFast);
            game.throw_bomb(muzzle.from, velocity);
        } else if (t.pressed || m_clicks) {
            m_clicks = false;
            game.click(muzzle.from);
        }
    }
    if (t.ammo > 0) game.hold_firing_pose();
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
    d.name = "Infector";
    d.level_name[kLevels - 1] = "Infecto-Bomb";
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
                             Shooter& shooter, std::uint32_t& weapon) {
    const orw_weapon_desc d = describe(mode, assets);
    g_state = State{&game, &shooter};
    return framework.register_weapon(&d, on_trigger, &g_state, &weapon);
}

}  // namespace rac3::infector
