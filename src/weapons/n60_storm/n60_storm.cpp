// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/n60_storm/n60_storm.hpp"

#include <algorithm>

#include "shared/page_group.hpp"
#include "weapons/n60_storm/balance_rac2.hpp"
#include "weapons/n60_storm/balance_rac3.hpp"

namespace rac3::n60_storm {

namespace {
constexpr std::uint32_t kLancer = 30;  // the stock weapon whose hand pose it borrows

struct State {
    const Balance* balance = nullptr;
    Game* game = nullptr;
    Storm* storm = nullptr;
};
State g_state;

// gun_target's cones for the two guns, as n60_update and n90_update call it. Without the lock-on mod.
constexpr float kDegree = 0.017453292f;
constexpr Cone cone_of(bool last) {
    Cone c{};
    c.range = 35.0f;
    c.near = (last ? 35.0f : 45.0f) * kDegree, c.far = 3.0f * kDegree;
    c.near_up = 45.0f * kDegree, c.far_up = (last ? 3.0f : 6.0f) * kDegree;
    return c;
}

// Each tick in hand.
void on_trigger(void* user, const orw_trigger* t) {
    const State& s = *static_cast<const State*>(user);
    if (!s.game->playing()) return;
    s.game->hide_stock_targeting();
    const std::size_t level = std::clamp<std::size_t>(t->level, 1, kLevels) - 1;
    Stance stance;
    if (!s.game->stance(level, stance)) return;
    Candidate found;
    if (s.game->target(stance.muzzles[0], cone_of(level + 1 == kLevels), found)) {
        stance.target = found.target, stance.target_at = found.aim;
        if (!s.game->aiming()) s.game->mark(found);
    }
    s.storm->tick({t->held != 0, t->pressed != 0, s.game->may_fire(), t->ammo, level}, stance, *s.balance, s.game->field());
    if (s.storm->flash().any) s.game->fired();
    if (s.storm->firing()) s.game->hold_firing_pose();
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
    d.name = "N60 Storm";
    d.level_name[kLevels - 1] = "N90 Hurricane";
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
                             Storm& storm, std::uint32_t& weapon) {
    const orw_weapon_desc d = describe(mode, assets);
    g_state = State{&balance(mode), &game, &storm};
    return framework.register_weapon(&d, on_trigger, &g_state, &weapon);
}

}  // namespace rac3::n60_storm
