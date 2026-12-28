// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/nitro_launcher/nitro_launcher.hpp"

#include <algorithm>
#include <cmath>

#include "shared/page_group.hpp"
#include "weapons/nitro_launcher/balance_rac2.hpp"
#include "weapons/nitro_launcher/balance_rac3.hpp"

namespace rac3::nitro_launcher {

namespace {
constexpr std::uint32_t kLancer = 30;  // the stock weapon whose hand pose it borrows
constexpr float kSecondsBetweenShots = 2.0f;  // 0.5 a second (the weapon table)
constexpr float kAimDelay = 2.0f / 3.0f;      // once in first person: 40 ticks of 60 a second
// The throw, in units and steps of a sixtieth of a second.
constexpr float kFarthest = 12.0f, kSpeed = 12.5f / 60.0f, kLobGravity = 16.0f / 3600.0f;
constexpr float kFastest = 0.5f, kFast = 0.366666675f;
constexpr float kMarkGravity = 13.0f / 3600.0f, kLastMarkGravity = 16.0f / 3600.0f;
// The Eruptor's is turned up by the first with a target, and down by the second without.
constexpr float kRaised = -0.17453292f, kLowered = 0.08726646f;
constexpr float kPi = 3.1415927f;

struct State {
    const orw_service_v1* framework = nullptr;
    Game* game = nullptr;
    Charges* charges = nullptr;
    float wait = 0.0f;           // seconds until the next charge
    float aim_wait = kAimDelay;  // seconds in first person until he may fire
    bool fired = false;          // since it last clicked
};
State g_state;

// Each tick in hand. As in RAC3 it goes on firing while the button is down.
void on_trigger(void* user, const orw_trigger* t) {
    State& s = *static_cast<State*>(user);
    if (!s.game->playing()) return;
    s.game->hide_stock_targeting();
    // Half a tick of slack: added-up ticks are never exactly the whole.
    const float slack = t->tick_seconds * 0.5f;
    if (s.wait > slack) s.wait -= t->tick_seconds;
    const bool aiming = s.game->aiming();
    if (!aiming) {
        s.aim_wait = kAimDelay;
    } else if (s.aim_wait > slack) {
        s.aim_wait -= t->tick_seconds;
    }
    const std::size_t level = std::clamp<std::size_t>(t->level, 1, kLevels) - 1;
    const bool last = level + 1 == kLevels;

    Vec from, to;
    if (!s.game->muzzle(muzzle_of(level), from)) return;
    const bool aimed = !aiming && s.game->target(from, to);
    if (!aimed) to = s.game->place() + s.game->aim() * kFarthest;
    Vec velocity = lob(from, to);
    if (t->ammo > 0) s.game->show_landing(from, velocity, last ? kLastMarkGravity : kMarkGravity);

    if (!t->held || !s.game->may_fire()) return;
    if ((!aiming || s.aim_wait <= slack) && s.wait <= slack) {
        if (t->ammo > 0 && s.framework->shoot(t->weapon) == ORW_OK) {
            s.wait = kSecondsBetweenShots;
            s.fired = true;
            s.game->start_firing_pose();
            if (last) velocity = turned(velocity, s.game->side(), aimed ? kRaised : kLowered);
            if (length(velocity) > kFastest) velocity = unit(velocity) * kFast;
            s.charges->throw_one(level, from, velocity);
            s.game->fired(level);
        } else if (t->ammo <= 0 && (t->pressed || s.fired)) {
            // Once at each press, and once when the button is still down after the last charge.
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

const Candidate* pick_target(Vec from, Vec aim, const std::vector<Candidate>& enemies,
                             const std::function<bool(const Candidate&)>& sees) {
    constexpr float kRange = 11.1f, kSideways = 0.39269909f, kUpOrDown = 1.5707964f;
    struct Found {
        const Candidate* candidate;
        float score;
    };
    std::vector<Found> found;
    const float heading = std::atan2(aim.y, aim.x), rise = std::atan2(aim.z, std::hypot(aim.x, aim.y));
    for (const Candidate& c : enemies) {
        const Vec way = c.aim - from;
        const float away = length(way);
        if (c.breakable || away > kRange) continue;
        const float yaw = std::fabs(std::remainder(std::atan2(way.y, way.x) - heading, 2.0f * kPi));
        const float pitch = std::fabs(std::atan2(way.z, std::hypot(way.x, way.y)) - rise);
        if (yaw > kSideways || pitch > kUpOrDown) continue;
        found.push_back({&c, yaw * 3.0f + pitch * 0.2f * away + away * 0.1f});
    }
    std::stable_sort(found.begin(), found.end(), [](const Found& a, const Found& b) { return a.score < b.score; });
    const auto seen = std::find_if(found.begin(), found.end(), [&](const Found& f) { return sees(*f.candidate); });
    return seen == found.end() ? nullptr : seen->candidate;
}

Vec lob(Vec from, Vec to) {
    const Vec way = to - from, flat = {way.x, way.y, 0.0f};
    // At least a step, for a target right above or below the gun.
    const float steps = std::max(length(flat) / kSpeed, 1.0f);
    Vec velocity = unit(flat) * kSpeed;
    velocity.z = (way.z + kLobGravity * steps * steps * 0.5f) / steps;
    return velocity;
}

bool find_landing(Vec from, Vec velocity, float gravity, Vec eye, const std::function<bool(Vec, Vec, Contact&)>& shot, Vec& at,
                  Vec& normal) {
    Vec place = from;
    for (int i = 0; i < 300; ++i) {
        const Vec before = place;
        for (int k = 0; k < 10; ++k) {
            place = place + velocity;
            velocity.z -= gravity;
        }
        Contact contact;
        if (shot(before, place, contact)) {
            at = eye + (contact.point - eye) * 0.94f;
            normal = unit(contact.normal, {0.0f, 0.0f, 1.0f});
            return true;
        }
        if (std::fabs(from.z - place.z) > 20.0f) return false;
    }
    return false;
}

orw_weapon_desc describe(BalanceMode mode, const Assets& assets) {
    const Balance& b = balance(mode);
    orw_weapon_desc d{};
    d.size = sizeof d;
    d.owner = "rac3-weapons";
    d.page_group = kPageGroup;
    d.id = kId;
    d.name = "Nitro Launcher";
    d.level_name[kLevels - 1] = "Nitro Eruptor";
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
                             Charges& charges, std::uint32_t& weapon) {
    const orw_weapon_desc d = describe(mode, assets);
    charges.use(balance(mode));
    g_state = State{};
    g_state.framework = &framework, g_state.game = &game, g_state.charges = &charges;
    return framework.register_weapon(&d, on_trigger, &g_state, &weapon);
}

}  // namespace rac3::nitro_launcher
