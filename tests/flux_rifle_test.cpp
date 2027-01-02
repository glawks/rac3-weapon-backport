// SPDX-License-Identifier: GPL-3.0-or-later
// What the Flux Rifle tells the framework in both balance modes, and its trigger.
#include "check.hpp"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <string>

#include "weapons/flux_rifle/flux_rifle.hpp"

using rac3::BalanceMode;
using rac3::Vec;
namespace flux = rac3::flux_rifle;

namespace {

orw_weapon_desc g_seen{};
orw_trigger_fn g_trigger = nullptr;
void* g_user = nullptr;
flux::Assets g_assets = flux::own_assets();

struct FakeGame final : flux::Game, flux::Field {
    bool in_play = true, may = true, scoped = false;
    int ammo = 0, asked = 0, starts = 0, kicks = 0, poses = 0, shots = 0, clicks = 0;

    bool playing() override { return in_play; }
    void hide_stock_targeting() override { ++asked; }
    bool may_fire() override { return ++asked, may; }
    bool stance(flux::Stance& out) override {
        ++asked;
        out = {{500, 500, 100}, {499, 500, 100}, {1, 0, 0}, scoped, {500, 500, 100.2f}, {1, 0, 0}};
        return true;
    }
    flux::Field& field() override { return *this; }
    void start_firing_pose() override { ++starts; }
    void hold_firing_pose() override { ++poses; }
    void kick() override { ++kicks; }

    bool shot(Vec, Vec, rac3::Target, rac3::Contact&) override { return false; }
    std::vector<rac3::Body> bodies() override { return {}; }
    std::uint32_t identity(int) override { return 1; }
    bool stops(int) override { return true; }
    void hurt(const rac3::Body&, bool, float, Vec, Vec) override {}
    bool spend() override { return ammo > 0 && ammo-- > 0; }
    void noise(flux::Noise n) override {
        if (n == flux::Noise::Shot) ++shots;
        if (n == flux::Noise::Empty) ++clicks;
    }
} g_game;

std::int32_t fake_register(const orw_weapon_desc* desc, orw_trigger_fn trigger, void* user, std::uint32_t* out) {
    g_seen = *desc, g_trigger = trigger, g_user = user;
    *out = 9;
    return ORW_OK;
}

void press(int ticks, bool held) {
    for (int i = 0; i < ticks; ++i) {
        orw_trigger t{};
        t.size = sizeof t;
        t.weapon = 9, t.held = held, t.pressed = held && i == 0, t.ammo = g_game.ammo, t.level = 1;
        g_trigger(g_user, &t);
    }
}

}  // namespace

int main() {
    flux::Rifle rifle(false);
    orw_service_v1 framework{};
    framework.size = sizeof framework;
    framework.register_weapon = fake_register;
    std::uint32_t weapon = 0;

    for (const BalanceMode mode : {BalanceMode::Rac3, BalanceMode::Rac2}) {
        CHECK(flux::register_weapon(framework, mode, g_assets, g_game, rifle, weapon) == ORW_OK && weapon == 9);
        const orw_weapon_desc& d = g_seen;
        CHECK(d.size == sizeof d && std::string(d.id) == "rac3-weapons/flux_rifle" && std::string(d.page_group) == "RaC3");
        CHECK(std::string(d.name) == "Flux Rifle" && std::string(d.level_name[4]) == "Splitter Rifle" && d.level_name[3] == nullptr);
        CHECK(d.look == 30 && d.flags == (ORW_FIRE_CUSTOM | ORW_FLAG_DRY_FIRE));
        CHECK(d.level_count == 5 && d.max_ammo == 10 && d.level_max_ammo[1] == 12 && d.level_max_ammo[4] == 15 && d.starting_ammo == 10);
        CHECK(d.level_xp[0] == 200 * 32 && d.level_xp[3] == 5200 * 32 && d.pickup_ammo == 1);
        CHECK(d.price == 75000 && d.ammo_price == 50 && d.vendor_planet == 0);
        const float damage[2][5] = {{5, 6.5f, 8.5f, 11, 15}, {15, 20, 25, 80, 140}};
        CHECK(std::equal(damage[mode == BalanceMode::Rac3], damage[mode == BalanceMode::Rac3] + 5, flux::balance(mode).damage.begin()));
        // Without RAC3's data the borrowed gun is held.
        CHECK(std::string(d.description).size() < 240 && d.level_model_source[0] == nullptr && d.menu_model_source == nullptr);
        for (const char* file : {d.icon_picture, d.level_menu_picture[0], d.level_menu_picture[4]}) CHECK(std::filesystem::exists(file));
        for (const flux::Clip& c : g_assets.noises) CHECK(c.files.size() == 1 && std::filesystem::exists(c.files[0]) && c.range > 0.0f);
    }

    // In a menu nothing of the game is asked.
    g_game.ammo = 3, g_game.in_play = false;
    press(60, true);
    CHECK(g_game.asked == 0 && g_game.shots == 0);
    g_game.in_play = true;

    // One shot a press, once it is out, and holding does nothing more.
    press(30, false), press(120, true);
    CHECK(g_game.shots == 1 && g_game.ammo == 2 && g_game.starts == 1 && g_game.kicks == 1 && g_game.poses == 2);
    press(1, false), press(1, true);
    CHECK(g_game.starts == 2);
    press(30, false), press(5, true);  // still loading
    CHECK(g_game.starts == 2);
    g_game.may = false;
    press(60, false), press(5, true);
    CHECK(g_game.starts == 2);
    g_game.may = true, g_game.ammo = 0;
    press(1, false), press(5, true);
    CHECK(g_game.starts == 2 && g_game.clicks == 1);
    // Through the scope he first has to have looked for a while.
    g_game.ammo = 1, g_game.scoped = true;
    press(39, false), press(1, true);
    CHECK(g_game.starts == 3);
    return report();
}
