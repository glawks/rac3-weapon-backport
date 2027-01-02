// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/suck_cannon/suck_cannon.hpp"

#include <algorithm>

#include "shared/page_group.hpp"
#include "weapons/suck_cannon/balance_rac2.hpp"
#include "weapons/suck_cannon/balance_rac3.hpp"

namespace rac3::suck_cannon {

namespace {
constexpr std::uint32_t kLancer = 30;  // the stock weapon that is in his hand underneath
constexpr int kBeforeGrabs = 20;       // ticks it sucks before it takes anything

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
    s.handler->tick({t->held != 0, level}, *s.game);
}
}  // namespace

void Handler::tick(const Trigger& t, Game& game) {
    ++m_ticks;
    if (!t.held) m_shooting = game.held() > 0 && !game.reeling();
    if (m_wait > 0) --m_wait;
    const bool may = game.may_fire();
    if (!m_shooting) {
        if (!t.held || !may) {
            m_sucked = 0;
            return;
        }
        ++m_sucked;
        const bool takes = m_sucked >= m_pace.ticks(kBeforeGrabs);
        game.suck(m_sucked == 1, takes, takes && m_ticks % 4 == 0);
        return;
    }
    m_sucked = 0;
    game.aim();
    if (!t.held || !may || m_wait > 0) return;
    if (game.shoot()) {
        m_wait = m_pace.ticks(30);
    } else {
        m_shooting = false;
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
    d.name = "Suck Cannon";
    d.level_name[kLevels - 1] = "Vortex Cannon";
    d.description = assets.description.c_str();
    if (!assets.icon.empty()) d.icon_picture = assets.icon.c_str();
    static_assert(kLevels <= ORW_MAX_LEVELS);
    for (std::size_t level = 0; level < assets.menu_pictures.size() && level < kLevels; ++level) {
        d.level_menu_picture[level] = assets.menu_pictures[level].c_str();
    }
    d.look = kLancer;
    d.flags = ORW_FIRE_CUSTOM | ORW_FLAG_DRY_FIRE;
    // Its ammo is what it has taken in: it starts empty, and none is sold.
    d.max_ammo = b.capacity.front();
    d.starting_ammo = 0;
    d.level_count = kLevels;
    std::transform(b.xp_points.begin(), b.xp_points.end(), d.level_xp,
                   [](std::uint32_t points) { return points * kXpUnitsPerPoint; });
    d.xp_scale = b.xp_scale;
    std::copy(b.capacity.begin(), b.capacity.end(), d.level_max_ammo);
    d.pickup_ammo = 1;
    // Both games put a gun on the hand's own axes, so it needs no turn and no offset.
    for (std::size_t level = 0; level < assets.guns.size() && level < kLevels; ++level) {
        if (assets.guns[level].model.empty()) continue;
        d.level_model_source[level] = assets.guns[level].model.c_str();
        d.level_model_scale[level] = assets.guns[level].scale;
    }
    d.price = b.price;
    d.ammo_price = 0;
    d.vendor_planet = b.vendor_planet;
    if (!assets.guns.empty() && !assets.guns.front().whole.empty()) {
        d.menu_model_source = assets.guns.front().whole.c_str();
        d.menu_model_scale = assets.guns.front().scale;
        d.menu_model_rotation[0] = -45.0f;
        d.menu_model_rotation[1] = -90.0f;
    }
    return d;
}

std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, const Assets& assets, Game& game,
                             Handler& handler, std::uint32_t& weapon) {
    const orw_weapon_desc d = describe(mode, assets);
    g_state = Hooked{&game, &handler};
    return framework.register_weapon(&d, on_trigger, &g_state, &weapon);
}

}  // namespace rac3::suck_cannon
