// SPDX-License-Identifier: GPL-3.0-or-later
// What the Infector tells the framework in both balance modes, and its trigger.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <string>

#include "shared/landing.hpp"
#include "weapons/infector/infector.hpp"

using rac3::BalanceMode;
using rac3::Vec;
namespace infector = rac3::infector;

namespace {

orw_weapon_desc g_seen{};
std::int32_t g_answer = ORW_OK;
orw_trigger_fn g_trigger = nullptr;
void* g_user = nullptr;
infector::Assets g_assets = infector::own_assets();

struct FakeGame final : infector::Game {
    bool in_play = true, may = true, there = true, eye = false, foe = false, turned = false;
    int ammo = 0, asked = 0, balls = 0, bombs = 0, clicks = 0, landings = 0;
    Vec along{}, thrown{}, from{};

    bool playing() override { return in_play; }
    void hide_stock_targeting() override { ++asked; }
    bool may_fire() override { return ++asked, may; }
    bool aiming() override { return ++asked, eye; }
    bool muzzle(std::size_t level, infector::Muzzle& out) override {
        out = {Vec{500, 500, 101} - Vec{infector::muzzle_of(level).y, 0, 0}, {1, 0, 0}, turned};
        return ++asked, there;
    }
    Vec place() override { return {500, 500, 100}; }
    Vec aim() override { return {1, 0, 0}; }
    bool target(Vec, const rac3::Cone& c, Vec& place) override {
        ++asked;
        CHECK(c.range == 11.1f && c.near > 0.39f && c.near < 0.4f && c.near_up > 0.78f);
        place = {504, 500, 100};
        return foe;
    }
    void show_landing(Vec, Vec, float) override { ++landings; }
    bool spend() override { return ammo > 0 && ammo-- > 0; }
    void shoot(std::size_t, Vec at, Vec way) override { ++balls, from = at, along = way; }
    void throw_bomb(Vec at, Vec velocity) override { ++bombs, from = at, thrown = velocity; }
    void click(Vec) override { ++clicks; }
    void hold_firing_pose() override { ++asked; }
} g_game;

std::int32_t fake_register(const orw_weapon_desc* desc, orw_trigger_fn trigger, void* user, std::uint32_t* out) {
    g_seen = *desc, g_trigger = trigger, g_user = user;
    if (g_answer == ORW_OK) *out = 9;
    return g_answer;
}

void press(int ticks, bool held, std::uint32_t level) {
    for (int i = 0; i < ticks; ++i) {
        orw_trigger t{};
        t.size = sizeof t;
        t.weapon = 9, t.held = held, t.pressed = held && i == 0, t.ammo = g_game.ammo, t.level = level;
        t.tick_seconds = 1.0f / 60.0f;
        g_trigger(g_user, &t);
    }
}

}  // namespace

int main() {
    infector::Shooter shooter(false);
    orw_service_v1 framework{};
    framework.size = sizeof framework;
    framework.register_weapon = fake_register;

    for (const BalanceMode mode : {BalanceMode::Rac3, BalanceMode::Rac2}) {
        std::uint32_t weapon = 0;
        CHECK(infector::register_weapon(framework, mode, g_assets, g_game, shooter, weapon) == ORW_OK && weapon == 9);
        const orw_weapon_desc& d = g_seen;
        CHECK(d.size == sizeof d && std::string(d.id) == "rac3-weapons/infector" && std::string(d.page_group) == "RaC3");
        CHECK(std::string(d.name) == "Infector" && std::string(d.level_name[4]) == "Infecto-Bomb" && d.level_name[3] == nullptr);
        CHECK(d.look == 30 && d.flags == (ORW_FIRE_CUSTOM | ORW_FLAG_DRY_FIRE));
        CHECK(d.level_count == 5 && d.max_ammo == 15 && d.level_max_ammo[2] == 18 && d.level_max_ammo[4] == 20 && d.starting_ammo == 15);
        CHECK(d.level_xp[0] == 400 * 32 && d.level_xp[3] == 7000 * 32 && d.pickup_ammo == 2);
        CHECK(d.price == 18000 && d.ammo_price == 20 && d.vendor_planet == 0);
        const float power[2][5] = {{3, 4, 5.5f, 7, 10}, {9, 12, 16, 20, 30}};
        CHECK(std::equal(power[mode == BalanceMode::Rac3], power[mode == BalanceMode::Rac3] + 5, infector::balance(mode).power.begin()));
        CHECK(std::filesystem::exists(g_assets.blob.mesh) && std::string(d.description).size() < 240 && d.menu_model_source == nullptr && d.level_model_source[0] == nullptr);
        for (const char* file : {d.icon_picture, d.level_menu_picture[0], d.level_menu_picture[4]}) CHECK(std::filesystem::exists(file));
        for (const infector::Sound& s : g_assets.sounds) CHECK(!s.files.empty() && std::filesystem::exists(s.files[0]) && s.range > 0.0f);
    }

    // In a menu nothing of the game is asked.
    g_game.ammo = 15, g_game.in_play = false;
    press(60, true, 1);
    CHECK(g_game.asked == 0 && g_game.ammo == 15 && g_game.balls == 0);
    g_game.in_play = true;

    // V1 to V4: one at a press, 45 ticks apart, and on and on only in first person.
    press(120, true, 1);
    CHECK(g_game.balls == 1 && g_game.ammo == 14 && g_game.from.x == 500.75f && g_game.along.x == 1.0f && g_game.landings == 0);
    press(1, true, 2), press(43, false, 2), press(1, true, 2);
    CHECK(g_game.balls == 2);
    press(1, true, 2);
    CHECK(g_game.balls == 3);
    g_game.eye = true;
    press(91, true, 1);
    CHECK(g_game.balls == 5);
    g_game.eye = false, g_game.ammo = 0;
    press(60, false, 1), press(30, true, 1);
    CHECK(g_game.balls == 5 && g_game.clicks == 1);
    press(1, false, 1), press(5, true, 1);
    CHECK(g_game.clicks == 2);

    // V5: while fire is held, 0.7 a second, in an arc to its target.
    g_game.ammo = 20;
    press(87, true, 5);
    CHECK(g_game.bombs == 2 && g_game.ammo == 18 && g_game.landings == 87 && g_game.thrown.x > 0.0f);
    press(90, false, 5);
    for (const bool foe : {false, true}) {
        g_game.foe = foe;
        press(1, true, 5);
        // It comes down where it was meant to: 12 ahead, or on the enemy.
        Vec at, normal;
        const auto floor = [](Vec a, Vec b, rac3::Contact& c) {
            if (b.z > 100.0f) return false;
            c = {a + (b - a) * ((a.z - 100.0f) / (a.z - b.z)), -1, {0, 0, 1}};
            return true;
        };
        CHECK(rac3::find_landing(g_game.from, g_game.thrown, 12.0f / 3600.0f, {500, 500, 100}, floor, at, normal));
        CHECK(std::fabs((at.x - 500.0f) / 0.94f - (foe ? 4.0f : 12.0f)) < 0.4f);
        press(90, false, 5);
    }
    // Straight up it does not go faster than RAC3 lets it.
    g_game.foe = false, g_game.turned = true;
    press(1, true, 5);
    CHECK(std::fabs(length(g_game.thrown) - 14.5f / 60.0f) < 1e-4f);
    g_game.turned = false;
    // In first person not at once.
    press(90, false, 5);
    const int before = g_game.bombs;
    g_game.eye = true;
    press(39, true, 5);
    CHECK(g_game.bombs == before);
    press(1, true, 5);
    CHECK(g_game.bombs == before + 1);

    infector::Assets assets = infector::own_assets();
    assets.guns[0].model = "v1", assets.guns[0].whole = "whole", assets.guns[0].scale = 0.5f, assets.guns[4].model = "v5";
    const orw_weapon_desc d = infector::describe(BalanceMode::Rac2, assets);
    CHECK(std::string(d.level_model_source[4]) == "v5" && d.level_model_scale[0] == 0.5f && std::string(d.menu_model_source) == "whole");

    // Without RAC3's files everything is the mod's own.
    int parts = 0;
    const std::filesystem::path nowhere = std::filesystem::temp_directory_path() / "rac3-weapons-no-such-folder";
    const infector::Assets bare = infector::rac3_assets(nowhere, nowhere, [&](const std::string&) { ++parts; });
    CHECK(parts == 9 && bare.blob.mesh == g_assets.blob.mesh && bare.guns[0].model.empty() && bare.icon == g_assets.icon && bare.description == g_assets.description);
    CHECK(bare.menu_pictures == g_assets.menu_pictures && bare.sounds[0].files == g_assets.sounds[0].files);

    g_answer = ORW_E_INVALID;
    std::uint32_t weapon = 0;
    CHECK(infector::register_weapon(framework, BalanceMode::Rac2, g_assets, g_game, shooter, weapon) == ORW_E_INVALID && weapon == 0);
    return report();
}
