// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/ry3no/ry3no.hpp"

#include <algorithm>

#include "shared/page_group.hpp"
#include "weapons/ry3no/balance_rac2.hpp"
#include "weapons/ry3no/balance_rac3.hpp"
#include "weapons/ry3no/volley.hpp"

namespace rac3::ry3no {

namespace {
// ryno_update: once in first person, no shot for 40 ticks of 60 a second, or 33 of 50 on PAL.
constexpr float kAimDelay = 2.0f / 3.0f;
constexpr std::uint32_t kLancer = 30;  // the stock weapon whose hand pose it borrows

// ryno_missile_update hits what it meets and splashes a tenth of that. From V2 on (func_L01_003DDDA8)
// the splash is all there is.
Warhead warhead(const Balance& b, std::uint32_t weapon, std::size_t level) {
    const bool first = level == 0;
    return {weapon, first ? b.damage[level] : 0.0f, first ? b.first_splash : b.damage[level], kVolleys[level].reach,
            kVolleys[level].blast};
}

// Which target missile `i` of a volley gets: ryno_update gives each target one missile, and all that are
// left to the best (target_next_unclaimed: the claim ending soonest, the first of equals). Its claims
// last 17 ticks, less than any wait between volleys, so none outlives its volley.
Candidate share(const std::vector<Candidate>& targets, std::size_t i) { return targets[i < targets.size() ? i : 0]; }

struct State {
    const orw_service_v1* framework = nullptr;
    const Balance* balance = nullptr;
    Game* game = nullptr;
    Missiles* missiles = nullptr;
    Strikes* strikes = nullptr;
    float wait = 0.0f;  // seconds until the next volley
    float aim_wait = kAimDelay;  // seconds in first person until he may fire
    bool fired = false;  // since it last clicked
};
State g_state;

// V5's volley: no targets, all of it to the rally point, and the strike there once the first is off.
void gather(State& s, const Volley& volley, const Warhead& w, Vec from, Vec direction) {
    const Vec rally = s.game->rally(kRallyAhead, kRallyUp);
    for (int i = 0; i < volley.missiles; ++i) {
        Missile& m = s.missiles->launch(volley.kind, w, from, direction);
        m.level = kLevels - 1;
        m.gathers = true;
        m.rally = rally;
        if (i == 0) s.strikes->start(rally, w.weapon, w.splash, m.delay);
    }
}

// Each tick in hand. As ryno_update does: a volley whenever the button is down, the wait is over,
// the hero may fire and there is ammo, one round for the whole volley, then the wait of the level it has now.
void on_trigger(void* user, const orw_trigger* t) {
    State& s = *static_cast<State*>(user);
    if (!s.game->playing()) return;
    // Half a tick of slack: added-up ticks are never exactly a second.
    if (s.wait > t->tick_seconds * 0.5f) s.wait -= t->tick_seconds;
    if (!s.game->aiming()) {
        s.aim_wait = kAimDelay;
    } else if (s.aim_wait > 0.0f) {
        s.aim_wait -= t->tick_seconds;
    }
    const std::size_t level = std::clamp<std::size_t>(t->level, 1, kLevels) - 1;
    const Volley& volley = kVolleys[level];
    const auto most = static_cast<std::size_t>(volley.missiles);
    const bool gathers = level + 1 == kLevels;
    const std::vector<Candidate> targets = gathers ? std::vector<Candidate>{} : s.game->targets(kCone, most);
    s.game->mark(targets);
    if (!t->held || !s.game->may_fire()) return;
    const bool ready = !s.game->aiming() || s.aim_wait <= t->tick_seconds * 0.5f;
    if (ready && s.wait <= t->tick_seconds * 0.5f && s.framework->shoot(t->weapon) == ORW_OK) {
        s.wait = s.balance->seconds_between_shots[level];
        s.fired = true;
        s.game->start_firing_pose();
        s.game->fired(level, kMuzzle);
        Vec from, direction;
        if (s.game->muzzle(kMuzzle, from, direction)) {
            const Warhead w = warhead(*s.balance, t->weapon, level);
            if (gathers) gather(s, volley, w, from, direction);
            // Something breakable in the way takes the first missile.
            Candidate obstacle;
            const std::size_t first = !gathers && s.game->breakable_at_muzzle(obstacle) ? 1 : 0;
            for (std::size_t i = 0; !gathers && i < most; ++i) {
                if (i >= first && targets.empty()) {
                    s.missiles->launch(volley.kind, w, from, direction).level = level;
                    continue;
                }
                const Candidate c = i < first ? obstacle : share(targets, i - first);
                const Vec course = s.game->gun_turns() ? direction : unit(c.aim - from, direction);
                s.missiles->launch(volley.kind, w, from, course, c.target).level = level;
            }
        }
    } else if (ready && t->ammo <= 0 && !s.game->recoiling() && (t->pressed || s.fired)) {
        // Empty, it clicks at each press, and once when the button is still down after the last volley.
        // There is no wait: ryno_update's is only for a gun with ammo.
        s.game->click();
        s.fired = false;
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
    d.name = "RY3NO";
    d.level_name[kLevels - 1] = "RYNOCIRATOR";
    d.description = assets.description.c_str();
    if (!assets.icon.empty()) d.icon_picture = assets.icon.c_str();
    for (std::size_t level = 0; level < assets.pictures.size() && level < kLevels; ++level) {
        d.level_menu_picture[level] = assets.pictures[level].c_str();
    }
    d.look = kLancer;
    d.flags = ORW_FIRE_CUSTOM | ORW_FLAG_DRY_FIRE;
    d.cooldown_seconds = 0.0f;  // on_trigger keeps the rate: it changes with the level
    d.max_ammo = b.max_ammo.front();
    d.starting_ammo = b.starting_ammo;
    d.level_count = kLevels;
    std::transform(b.xp_points.begin(), b.xp_points.end(), d.level_xp,
                   [](std::uint32_t points) { return points * kXpUnitsPerPoint; });
    d.xp_scale = b.xp_scale;
    std::copy(b.max_ammo.begin(), b.max_ammo.end(), d.level_max_ammo);
    d.pickup_ammo = b.crate_ammo;
    const std::vector<Gun>& guns = assets.guns;
    // Both games put a gun's own axes on the hand's, so it needs no turn and no offset.
    static_assert(kLevels <= ORW_MAX_LEVELS);
    for (std::size_t level = 0; level < guns.size() && level < kLevels; ++level) {
        if (guns[level].model.empty()) continue;
        d.level_model_source[level] = guns[level].model.c_str();
        d.level_model_scale[level] = guns[level].scale;
    }
    d.price = b.price;
    d.ammo_price = b.ammo_price;
    d.vendor_planet = b.vendor_planet;
    // The vendor's preview: upright with the turn that stands RAC1's Blaster up, whose axes are the same.
    if (!guns.empty() && !guns[0].whole.empty()) {
        d.menu_model_source = guns[0].whole.c_str();
        d.menu_model_scale = guns[0].scale;
        d.menu_model_rotation[0] = -45.0f;
        d.menu_model_rotation[1] = -90.0f;
    }
    return d;
}

std::int32_t register_weapon(const orw_service_v1& framework, BalanceMode mode, const Assets& assets, Game& game,
                             Missiles& missiles, Strikes& strikes, std::uint32_t& weapon) {
    const orw_weapon_desc d = describe(mode, assets);
    g_state = State{&framework, &balance(mode), &game, &missiles, &strikes};
    return framework.register_weapon(&d, on_trigger, &g_state, &weapon);
}

}  // namespace rac3::ry3no
