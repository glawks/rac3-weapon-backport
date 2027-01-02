// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/plasma_whip/plasma_whip.hpp"

#include <algorithm>

#include "shared/page_group.hpp"
#include "weapons/plasma_whip/balance_rac2.hpp"
#include "weapons/plasma_whip/balance_rac3.hpp"

namespace rac3::plasma_whip {

namespace {
constexpr std::uint32_t kLancer = 30;  // the stock weapon that is in his hand underneath

struct Hooked {
    Game* game = nullptr;
    Handler* handler = nullptr;
};
Hooked g_state;

// Each tick in hand.
void on_trigger(void* user, const orw_trigger* t) {
    const Hooked& s = *static_cast<const Hooked*>(user);
    if (!s.game->playing()) return;
    s.game->hide_stock_targeting();
    const std::size_t level = std::clamp<std::size_t>(t->level, 1, kLevels) - 1;
    s.handler->tick({t->pressed != 0, t->ammo, level}, *s.game);
}

// From which frame of a strike's animation the next can follow, and from which one the press for it counts: the
// wrench's own table, which the whip uses. The three swings, then the slam.
struct Chain {
    int buffer, next;
};
constexpr Chain kSwings[3] = {{19, 23}, {7, 11}, {16, 19}};
constexpr Chain kAfterSlam = {32, 28};
}  // namespace

void Handler::tick(const Trigger& t, Game& game) {
    m_since_press = t.pressed ? 0 : std::min(m_since_press + 1, kLong);
    if (m_quiet > 0) --m_quiet;
    if (t.pressed && t.ammo <= 0) {
        game.click();
        return;
    }
    if (t.ammo <= 0 || game.thrown()) return;
    const Stance s = game.stance();
    if (s.hands_full || s.looks_through || s.slipping) return;
    if (t.pressed) {
        if (m_quiet == 0 && s.state != kCombo) {
            m_quiet = m_pace.ticks(25);
            game.swish(t.level);
        }
        attack(s, game);
    }
    if (s.mode == kModeAttack) follow_up(s, game);
}

// A press that starts something.
void Handler::attack(const Stance& s, Game& game) {
    const auto strike = [&](State how) {
        m_since_press = kLong;
        if (game.spend()) game.strike(how);
    };
    if (s.mode == kModeIdle || s.mode == kModeRun || (s.mode == kModeJump && s.landed) || s.mode == kModeCrouch) {
        const bool looks = (s.state == kLook || s.looking) && s.timer >= m_pace.ticks(21);
        if (!looks && !s.throw_button) {
            strike(kCombo);
            return;
        }
        m_since_press = kLong;
        if (game.spend()) game.toss(looks);
        return;
    }
    switch (s.state) {
    case kFall:
    case kJump:
    case kPackGlide:
    case kRunJump:
    case kWallJump:
    case kSwingFall:
    case kJump137: break;
    case kDoubleJump:
        if (s.frame > 32.0f) break;
        return;
    case kHighJump:
        if (s.frame > (s.high_jump_way == 3 ? 20.0f : 18.0f)) break;
        return;
    default: return;
    }
    if (s.timer < m_pace.ticks(11)) return;
    const bool high = s.above_ground > (s.falling ? 0.57f : 0.1f) || (s.state == kPackGlide && s.above_ground > 0.57f);
    if (!high) {
        strike(kCombo);
    } else if (!s.rail_near) {
        strike(kSlam);
    }
}

// One strike after the other, from a press in the middle of the last one.
void Handler::follow_up(const Stance& s, Game& game) {
    if ((s.state != kCombo && s.state != kSlam) || s.changing) return;
    const Chain& chain = s.state == kSlam ? kAfterSlam : kSwings[std::clamp(s.swing, 0, 2)];
    if (s.frame < static_cast<float>(chain.next)) return;
    const int window = std::clamp((static_cast<int>(s.frame) - chain.buffer) * 2, 1, 15);
    if (m_since_press >= window) return;
    m_since_press = kLong;
    if (!game.spend()) return;
    if (s.throw_button) {
        game.toss(false);
    } else {
        game.strike(kCombo);
    }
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
    d.name = "Plasma Whip";
    d.level_name[kLevels - 1] = "Quantum Whip";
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
    // Both games put what he holds on the hand's own axes, so it needs no turn and no offset.
    for (std::size_t level = 0; level < kLevels; ++level) {
        d.level_model_source[level] = assets.handle.model.c_str();
        d.level_model_scale[level] = assets.handle.scale;
    }
    d.price = b.price;
    d.ammo_price = b.ammo_price;
    d.vendor_planet = b.vendor_planet;
    d.menu_model_source = assets.handle.whole.c_str();
    d.menu_model_scale = assets.handle.scale;
    d.menu_model_rotation[0] = -45.0f;
    d.menu_model_rotation[1] = -90.0f;
    return d;
}

std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, const Assets& assets, Game& game,
                             Handler& handler, std::uint32_t& weapon) {
    const orw_weapon_desc d = describe(mode, assets);
    g_state = Hooked{&game, &handler};
    return framework.register_weapon(&d, on_trigger, &g_state, &weapon);
}

}  // namespace rac3::plasma_whip
