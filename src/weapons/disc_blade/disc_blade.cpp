// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/disc_blade/disc_blade.hpp"

#include <algorithm>

#include "shared/page_group.hpp"
#include "weapons/disc_blade/balance_rac2.hpp"
#include "weapons/disc_blade/balance_rac3.hpp"

namespace rac3::disc_blade {

namespace {
constexpr std::uint32_t kLancer = 30;  // the stock weapon whose hand pose it borrows

// func_L01_0036FF90 (NTSC-U func_L01_0036EFC0): the ticks between shots are half a second on both.
constexpr float kSecondsBetweenShots = 0.5f;
constexpr float kRange = 20.0f, kLaterRange = 35.0f;  // units, the second from V4 on
constexpr float kNearCone = 0.785398185f, kFarCone = 0.532325447f;
constexpr float kUpAtTarget = 1.05592418f, kUpAhead = 0.392699093f;  // radians
// In first person the target is what his sight is on: within the 0.98 RAC3 asks for (a cosine), up to 150 off.
constexpr Cone kSight = {150.0f, 0.200334842f, 0.200334842f};

// approximation: RAC3's own offsets (disc_blade_muzzle_offset and disc_blade_barrel_offset_a and _b) are in
// its data and not read yet. The first is the Rift Inducer's.
constexpr Vec kMuzzle = {0.0f, -0.7f, 0.0f};
constexpr Vec kBarrels[] = {{0.0f, -0.9f, 0.12f}, {0.0f, -0.9f, -0.12f}};

struct State {
    const orw_service_v1* framework = nullptr;
    Game* game = nullptr;
    Discs* discs = nullptr;
    float wait = 0.0f;   // seconds until the next shot
    int barrel = 0;      // V5's next one
};
State g_state;

void shoot(State& s, std::size_t level, const Candidate* seen) {
    const bool last = level + 1 == kLevels, aiming = s.game->aiming();
    const Vec muzzle = last ? kBarrels[s.barrel] : kMuzzle;
    if (last) s.barrel ^= 1;
    Candidate sight;
    // The mark's own target does not count in first person.
    if (aiming) seen = s.game->target_in_sight(kSight, sight) ? &sight : nullptr;
    Stance stance;
    if (s.game->stance(muzzle, stance)) {
        Vec way = stance.ahead, place;
        if (!aiming) {
            const bool at_target = seen != nullptr && s.game->place(seen->target, place);
            if (at_target) way = unit(place - stance.from, way);
            // V1 to V4 throw it up, and it comes down on the target.
            if (!last) way = turned(way, stance.side, -(at_target ? kUpAtTarget : kUpAhead));
        }
        s.discs->launch(level, stance.from, way * (last ? kLastSpeed : kSpeed), stance.side, aiming ? &stance.camera_up : nullptr,
                        seen != nullptr ? seen->target : Target{});
    }
    s.game->fired(muzzle, last);
}

// Each tick in hand. As in RAC3 it goes on firing while the button is down.
void on_trigger(void* user, const orw_trigger* t) {
    State& s = *static_cast<State*>(user);
    s.game->hide_stock_targeting();
    // Half a tick of slack: added-up ticks are never exactly half a second.
    const float slack = t->tick_seconds * 0.5f;
    if (s.wait > slack) s.wait -= t->tick_seconds;
    const std::size_t level = std::clamp<std::size_t>(t->level, 1, kLevels) - 1;
    Candidate marked;
    const bool any = s.game->target({level >= 3 ? kLaterRange : kRange, kNearCone, kFarCone}, marked);
    if (t->held && s.wait <= slack && s.game->may_fire() && t->ammo > 0 && s.framework->shoot(t->weapon) == ORW_OK) {
        s.wait = kSecondsBetweenShots;
        s.game->start_firing_pose();
        shoot(s, level, any ? &marked : nullptr);
    } else if (t->pressed && t->ammo <= 0) {
        s.game->click(level + 1 == kLevels);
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
    d.name = "Disc Blade Gun";
    d.level_name[kLevels - 1] = "Multi-Disc Gun";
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
    if (!assets.guns.empty() && !assets.guns[0].model.empty()) {
        d.menu_model_source = assets.guns[0].model.c_str();
        d.menu_model_scale = assets.guns[0].scale;
        d.menu_model_rotation[0] = -45.0f;
        d.menu_model_rotation[1] = -90.0f;
    }
    return d;
}

std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, const Assets& assets, Game& game,
                             Discs& discs, std::uint32_t& weapon) {
    const orw_weapon_desc d = describe(mode, assets);
    g_state = State{&framework, &game, &discs};
    return framework.register_weapon(&d, on_trigger, &g_state, &weapon);
}

}  // namespace rac3::disc_blade
