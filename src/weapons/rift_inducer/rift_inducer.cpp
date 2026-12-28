// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/rift_inducer/rift_inducer.hpp"

#include <algorithm>

#include "shared/page_group.hpp"
#include "weapons/rift_inducer/balance_rac2.hpp"
#include "weapons/rift_inducer/balance_rac3.hpp"

namespace rac3::rift_inducer {

namespace {
constexpr std::uint32_t kLancer = 30;  // the stock weapon whose hand pose it borrows

// func_L01_003739C0 (NTSC-U func_L01_00372990): the ticks between shots are half a second on both.
constexpr float kSecondsBetweenShots = 0.5f;
// In the gun's own axes: V5's gun is another model.
constexpr Vec kMuzzle = {0.0f, -0.7f, 0.0f}, kRipperMuzzle = {0.0f, -1.0f, 0.0f};

struct State {
    const orw_service_v1* framework = nullptr;
    Game* game = nullptr;
    Rifts* rifts = nullptr;
    float wait = 0.0f;  // seconds until the next shot
};
State g_state;

// Each tick in hand. As in RAC3, one shot for each press: holding the button down fires no more, and
// a press during the wait is lost.
void on_trigger(void* user, const orw_trigger* t) {
    State& s = *static_cast<State*>(user);
    if (!s.game->playing()) return;
    s.game->hide_stock_targeting();
    // Half a tick of slack: added-up ticks are never exactly half a second.
    const float slack = t->tick_seconds * 0.5f;
    if (s.wait > slack) s.wait -= t->tick_seconds;
    const bool ripper = t->level >= kLevels;
    if (t->pressed && s.wait <= slack && s.game->may_fire()) {
        if (t->ammo <= 0) {
            s.game->click(ripper);
        } else if (s.framework->shoot(t->weapon) == ORW_OK) {
            s.wait = kSecondsBetweenShots;
            s.game->start_firing_pose();
            Vec from, along, up, side;
            const Vec muzzle = ripper ? kRipperMuzzle : kMuzzle;
            if (s.game->aim(muzzle, from, along, up, side)) s.rifts->launch(from, along, up, side);
            s.game->fired(muzzle, ripper);
        }
    }
    if (s.wait > slack) s.game->hold_firing_pose();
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
    d.name = "Rift Inducer";
    d.level_name[kLevels - 1] = "Rift Ripper";
    d.description = assets.description.c_str();
    if (!assets.icon.empty()) d.icon_picture = assets.icon.c_str();
    for (std::size_t level = 0; level < assets.menu_pictures.size() && level < kLevels; ++level) {
        d.level_menu_picture[level] = assets.menu_pictures[level].c_str();
    }
    d.look = kLancer;
    d.flags = ORW_FIRE_CUSTOM | ORW_FLAG_DRY_FIRE;
    d.max_ammo = b.max_ammo.front();
    d.starting_ammo = b.starting_ammo;
    d.level_count = kLevels;
    static_assert(kLevels <= ORW_MAX_LEVELS);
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
    // The vendor's preview, turned as the RY3NO's is: RAC3's guns share their axes.
    if (!assets.guns.empty() && !assets.guns[0].whole.empty()) {
        d.menu_model_source = assets.guns[0].whole.c_str();
        d.menu_model_scale = assets.guns[0].scale;
        d.menu_model_rotation[0] = -45.0f;
        d.menu_model_rotation[1] = -90.0f;
    }
    return d;
}

std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, const Assets& assets, Game& game,
                             Rifts& rifts, std::uint32_t& weapon) {
    const orw_weapon_desc d = describe(mode, assets);
    g_state = State{&framework, &game, &rifts};
    return framework.register_weapon(&d, on_trigger, &g_state, &weapon);
}

}  // namespace rac3::rift_inducer
