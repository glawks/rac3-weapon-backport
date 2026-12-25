// SPDX-License-Identifier: GPL-3.0-or-later
// What the Rift Inducer tells the framework in both balance modes, and its trigger.
#include "check.hpp"

#include <algorithm>
#include <cstdint>
#include <string>

#include "shared/rumble.hpp"
#include "weapons/rift_inducer/rift_inducer.hpp"

using rac3::BalanceMode;
namespace rift = rac3::rift_inducer;

namespace {

orw_weapon_desc g_seen{};
std::int32_t g_answer = ORW_OK;
orw_trigger_fn g_trigger = nullptr;
void* g_user = nullptr;
int g_shots = 0;
rift::Assets g_assets = rift::own_assets();

struct FakeGame final : rift::Game {
    bool in_play = true;
    int hidden = 0;
    bool may = true, gun = true;
    int posed = 0, held = 0, fires = 0, clicks = 0;
    bool last = false;
    rac3::Vec muzzle;
    bool playing() override { return in_play; }
    void hide_stock_targeting() override { ++hidden; }
    bool may_fire() override { return may; }
    bool aim(rac3::Vec at, rac3::Vec& from, rac3::Vec& along, rac3::Vec& up, rac3::Vec& side) override {
        muzzle = at;
        from = {500, 500, 100}, along = {1, 0, 0}, up = {0, 0, 1}, side = {0, 1, 0};
        return gun;
    }
    void fired(rac3::Vec at, bool ripper) override {
        CHECK(at.y == muzzle.y);
        ++fires, last = ripper;
    }
    void click(bool ripper) override { ++clicks, last = ripper; }
    void start_firing_pose() override { ++posed; }
    void hold_firing_pose() override { ++held; }
} g_game;

std::int32_t fake_register(const orw_weapon_desc* desc, orw_trigger_fn trigger, void* user, std::uint32_t* out) {
    g_seen = *desc, g_trigger = trigger, g_user = user;
    if (g_answer == ORW_OK) *out = 9;
    return g_answer;
}
int g_ammo = 0;
std::int32_t fake_shoot(std::uint32_t weapon) {
    CHECK(weapon == 9);
    if (g_ammo <= 0) return ORW_E_NO_AMMO;
    --g_ammo;
    ++g_shots;
    return ORW_OK;
}

// `ticks` ticks with the button as `pressed` says for each.
template <class Pressed>
int shots_in(int ticks, float rate, std::uint32_t level, Pressed pressed) {
    const int before = g_shots;
    bool was = false;
    for (int i = 0; i < ticks; ++i) {
        const bool now = pressed(i);
        orw_trigger t{};
        t.size = sizeof t;
        t.weapon = 9, t.held = now, t.pressed = now && !was, t.ammo = g_ammo, t.level = level;
        t.tick_seconds = 1.0f / rate;
        was = now;
        g_trigger(g_user, &t);
    }
    return g_shots - before;
}

void check_trigger(const orw_service_v1& framework, float rate) {
    rift::Rifts rifts(rate == 50.0f ? rift::kPal : rift::kNtsc);
    std::uint32_t weapon = 0;
    CHECK(rift::register_weapon(framework, BalanceMode::Rac2, g_assets, g_game, rifts, weapon) == ORW_OK);
    const int second = static_cast<int>(rate), half = second / 2;
    const auto never = [](int) { return false; };
    const auto always = [](int) { return true; };
    const auto mashed = [](int i) { return i % 2 == 0; };

    g_game = FakeGame{};
    g_ammo = 100;
    g_game.in_play = false;  // in a menu, or before the level is entered
    CHECK(shots_in(second, rate, 1, always) == 0 && g_game.clicks == 0);
    g_game.in_play = true;
    CHECK(shots_in(second * 3, rate, 1, always) == 1);  // held: one
    CHECK(g_game.hidden == second * 3 && g_game.posed == 1 && g_game.held == half);
    CHECK(rifts.all().size() == 1 && rifts.all()[0].flying() && g_game.muzzle.y == -0.7f);
    CHECK(shots_in(half * 6, rate, 1, [&](int i) { return i % half == 0; }) == 6);     // one every half second
    CHECK(shots_in(half, rate, 1, never) == 0);
    // A press a tick too early is lost.
    CHECK(shots_in(half, rate, 1, [&](int i) { return i == 0 || i == half - 1; }) == 1);
    CHECK(shots_in(second, rate, 1, never) == 0);
    const int fast = shots_in(second * 2, rate, 4, mashed);
    CHECK(fast == 4 && g_game.muzzle.y == -0.7f);
    CHECK(shots_in(second, rate, 1, never) == 0);
    CHECK(!g_game.last && g_game.clicks == 0);
    CHECK(shots_in(1, rate, 5, always) == 1 && g_game.muzzle.y == -1.0f && g_game.last);  // V5's gun
    CHECK(shots_in(second, rate, 5, never) == 0);

    g_game.may = false;  // on a ledge
    CHECK(shots_in(second, rate, 1, mashed) == 0);
    g_game.may = true;
    rifts.clear();
    g_ammo = 2;
    CHECK(shots_in(second * 4, rate, 1, mashed) == 2 && g_ammo == 0 && rifts.all().size() == 2);
    // Empty, it clicks at each press and not while the button stays down.
    g_game.clicks = 0;
    CHECK(shots_in(second, rate, 1, always) == 0 && g_game.clicks == 1);
    CHECK(shots_in(10, rate, 5, mashed) == 0 && g_game.clicks == 6 && g_game.last);
}

}  // namespace

int main() {
    rift::Rifts rifts(rift::kNtsc);
    orw_service_v1 framework{};
    framework.size = sizeof framework;
    framework.register_weapon = fake_register;
    framework.shoot = fake_shoot;

    for (const BalanceMode mode : {BalanceMode::Rac2, BalanceMode::Rac3}) {
        std::uint32_t weapon = 0;
        CHECK(rift::register_weapon(framework, mode, g_assets, g_game, rifts, weapon) == ORW_OK && weapon == 9);
        const orw_weapon_desc& d = g_seen;
        CHECK(d.size == sizeof d);
        CHECK(std::string(d.owner) == "rac3-weapons" && std::string(d.id) == "rac3-weapons/rift-inducer");
        CHECK(std::string(d.name) == "Rift Inducer" && std::string(d.level_name[4]) == "Rift Ripper");
        CHECK(d.level_name[3] == nullptr);
        CHECK(d.look == 30 && d.flags == (ORW_FIRE_CUSTOM | ORW_FLAG_DRY_FIRE));
        const std::int32_t caps[] = {8, 8, 10, 10, 12};
        CHECK(d.level_count == 5 && std::equal(caps, caps + 5, d.level_max_ammo));
        CHECK(d.max_ammo == 8 && d.starting_ammo == 8);
        const std::uint32_t points[] = {800, 2400, 6400, 12400};
        for (int i = 0; i < 4; ++i) CHECK(d.level_xp[i] == points[i] * 32);
        CHECK(d.pickup_ammo == 1);
        const bool rac3_mode = mode == BalanceMode::Rac3;
        CHECK(d.price == (rac3_mode ? 180000 : 120000) && d.ammo_price == 100);
        CHECK(d.vendor_planet == (rac3_mode ? 13 : 12) && d.xp_scale == 10.0f);
        const float damage[2][5] = {{17, 22, 25, 28, 33}, {50, 65, 75, 85, 100}};
        CHECK(std::equal(damage[rac3_mode], damage[rac3_mode] + 5, rift::balance(mode).damage.begin()));
        CHECK(std::string(d.icon_picture) == "assets/rift_inducer_icon.png");
        CHECK(std::string(d.level_menu_picture[4]) == "assets/rift_inducer_picture.png");
        CHECK(d.menu_model_source == nullptr && std::string(d.description).size() < 240);
        CHECK(d.level_model_source[0] == nullptr);  // no gun of its own without RAC3
    }

    for (const float rate : {50.0f, 60.0f}) check_trigger(framework, rate);

    // With RAC3's guns.
    rift::Assets assets = rift::own_assets();
    for (std::size_t i = 0; i < assets.guns.size(); ++i) assets.guns[i].model = "v" + std::to_string(i + 1), assets.guns[i].whole = "w" + std::to_string(i + 1), assets.guns[i].scale = 0.5f;
    const orw_weapon_desc d = rift::describe(BalanceMode::Rac2, assets);
    CHECK(std::string(d.level_model_source[4]) == "v5" && d.level_model_scale[0] == 0.5f);
    CHECK(std::string(d.menu_model_source) == "w1" && d.menu_model_scale == 0.5f);

    // Its movements: unfolding, rest, and the recoil from the tick of the shot on.
    const rift::Gun gun = {"", "", "", 1.0f, 0.25f, 0.5f};
    rift::GunMotion motion;
    CHECK(motion.tick(gun, 0.1f, 0.1f).clip == 0 && motion.tick(gun, 0.1f, 0.3f).clip == 1);
    motion.fired();
    const auto kick = motion.tick(gun, 0.1f, 1.0f);
    CHECK(kick.clip == 2 && kick.seconds == 0.0f && motion.tick(gun, 0.1f, 1.0f).seconds == 0.1f);
    for (int i = 0; i < 4; ++i) motion.tick(gun, 0.1f, 1.0f);
    CHECK(motion.tick(gun, 0.1f, 1.0f).clip == 1);
    for (const bool pal : {false, true}) {
        for (const std::size_t level : {0u, 4u}) {
            rift::GunGlow glow(pal);
            CHECK(glow.tick(5, level) == rift::GunGlow::kRest);
            float low = 999.0f, high = 0.0f;
            for (int i = 0; i < 400; ++i) {
                const float now = glow.tick(100, level);
                low = std::min(low, now), high = std::max(high, now);
            }
            CHECK(low > (level == 4 ? 78.9f : 46.9f) && low < (level == 4 ? 80.0f : 48.0f));
            CHECK(high < (level == 4 ? 191.1f : 175.1f) && high > (level == 4 ? 190.0f : 174.0f));
        }
    }

    // The small motor alone, which leaves room for no other of its kind.
    rac3::Rumble shake;
    shake.start_small(rift::rumble(false));
    int on = 0, ticks = 0;
    for (int i = 0; i < 20; ++i) {
        const auto now = shake.tick();
        CHECK(now.large == 0);
        on += now.small;
        if (now.small) ticks = i + 1;
    }
    CHECK(on == 5 && ticks <= 9);
    shake.start(210, 3);
    shake.start_small(rift::rumble(false));
    for (int i = 0; i < 3; ++i) CHECK(shake.tick().large == 210);
    CHECK(shake.tick().large == 0 && !shake.tick().small);

    g_answer = ORW_E_INVALID;
    std::uint32_t weapon = 0;
    CHECK(rift::register_weapon(framework, BalanceMode::Rac2, g_assets, g_game, rifts, weapon) == ORW_E_INVALID && weapon == 0);
    return report();
}
