// SPDX-License-Identifier: GPL-3.0-or-later
// What the Shock Blaster tells the framework in both balance modes, and its trigger.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "weapons/shock_blaster/shock_blaster.hpp"

using rac3::BalanceMode;
using rac3::Vec;
namespace shock = rac3::shock_blaster;

namespace {

orw_weapon_desc g_seen{};
std::int32_t g_answer = ORW_OK;
orw_trigger_fn g_trigger = nullptr;
void* g_user = nullptr;
shock::Assets g_assets = shock::own_assets();

struct FakeGame final : shock::Game, shock::Field {
    bool in_play = true, may = true, there = true;
    int ammo = 0, asked = 0, posed = 0, held_poses = 0, shakes = 0;

    bool playing() override { return in_play; }
    void hide_stock_targeting() override { ++asked; }
    bool may_fire() override { return ++asked, may; }
    bool raised() override { return ++asked, false; }
    bool stance(std::size_t, shock::Stance& out) override {
        ++asked;
        out.muzzle = out.tip = {501, 500, 101}, out.gun = {500, 500, 101}, out.hero = {500, 500, 100}, out.eye = {494, 500, 103};
        out.x = out.z = out.up = {0, 0, 1}, out.y = {-1, 0, 0}, out.aim = out.ahead = {1, 0, 0};
        return there;
    }
    shock::Field& field() override { return *this; }
    void start_firing_pose() override { ++posed; }
    void hold_firing_pose() override { ++held_poses; }
    void shake() override { ++shakes; }

    bool shot(Vec, Vec, rac3::Contact&) override { return ++asked, false; }
    std::vector<rac3::Body> bodies() override { return ++asked, std::vector<rac3::Body>{}; }
    std::uint32_t identity(int) override { return 0; }
    std::vector<rac3::Candidate> enemies() override { return {}; }
    bool aim(rac3::Target, Vec&) override { return false; }
    void let_through(int) override {}
    void solid() override {}
    void hurt(const rac3::Body&, float, Vec, Vec) override {}
    bool spend() override { return ammo > 0 && ammo-- > 0; }
    void noise(shock::Noise) override {}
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
    shock::Blaster blaster(false);
    orw_service_v1 framework{};
    framework.size = sizeof framework;
    framework.register_weapon = fake_register;

    for (const BalanceMode mode : {BalanceMode::Rac3, BalanceMode::Rac2}) {
        std::uint32_t weapon = 0;
        CHECK(shock::register_weapon(framework, mode, g_assets, g_game, blaster, weapon) == ORW_OK && weapon == 9);
        const orw_weapon_desc& d = g_seen;
        CHECK(d.size == sizeof d && std::string(d.id) == "rac3-weapons/shock_blaster" && std::string(d.page_group) == "RaC3");
        CHECK(std::string(d.name) == "Shock Blaster" && std::string(d.level_name[4]) == "Shock Cannon" && d.level_name[3] == nullptr);
        CHECK(d.look == 30 && d.flags == (ORW_FIRE_CUSTOM | ORW_FLAG_DRY_FIRE));
        CHECK(d.level_count == 5 && d.max_ammo == 30 && d.level_max_ammo[1] == 35 && d.level_max_ammo[4] == 50 && d.starting_ammo == 30);
        CHECK(d.level_xp[0] == 150 * 32 && d.level_xp[3] == 2250 * 32 && d.pickup_ammo == 4);
        const bool rac3_mode = mode == BalanceMode::Rac3;
        CHECK(d.price == (rac3_mode ? 1 : 10000) && d.ammo_price == 5 && d.vendor_planet == 0);
        const float damage[2][5] = {{3, 4, 5, 6, 8}, {2, 2.5f, 3, 4, 5}};
        CHECK(std::equal(damage[rac3_mode], damage[rac3_mode] + 5, shock::balance(mode).damage.begin()));
        CHECK(std::string(d.description).size() < 240 && d.menu_model_source == nullptr && d.level_model_source[0] == nullptr);
        for (const char* file : {d.icon_picture, d.level_menu_picture[0], d.level_menu_picture[4]}) CHECK(std::filesystem::exists(file));
        for (const shock::Clip& c : g_assets.noises) CHECK(std::filesystem::exists(c.file) && c.range > 0.0f);
    }

    // In a menu nothing of the game is asked.
    g_game.ammo = 30, g_game.in_play = false;
    press(60, true, 5);
    CHECK(g_game.asked == 0 && blaster.charge() == 0 && g_game.ammo == 30);
    g_game.in_play = true;
    press(90, true, 5);
    CHECK(blaster.charged() && g_game.posed == 1 && g_game.shakes == 1 && g_game.ammo == 29 && g_game.held_poses == 90);
    press(1, false, 5);
    CHECK(blaster.beam() > 0 && g_game.ammo == 19 && g_game.posed == 2);
    press(60, false, 5);
    CHECK(!blaster.busy() && g_game.posed == 2 && g_game.held_poses < 90 + 40);
    g_game.there = false;
    press(30, true, 1);
    CHECK(g_game.posed == 2);

    shock::Assets assets = shock::own_assets();
    assets.guns[0].model = "v1", assets.guns[0].whole = "whole", assets.guns[0].scale = 0.5f, assets.guns[4].model = "v5";
    const orw_weapon_desc d = shock::describe(BalanceMode::Rac2, assets);
    CHECK(std::string(d.level_model_source[4]) == "v5" && d.level_model_scale[0] == 0.5f && std::string(d.menu_model_source) == "whole");

    // Without RAC3's files everything is the mod's own.
    int parts = 0;
    const std::filesystem::path nowhere = std::filesystem::temp_directory_path() / "rac3-weapons-no-such-folder";
    const shock::Assets bare = shock::rac3_assets(nowhere, nowhere, [&](const std::string&) { ++parts; });
    CHECK(parts == 8 && bare.guns[0].model.empty() && bare.icon == g_assets.icon && bare.description == g_assets.description);
    CHECK(bare.menu_pictures == g_assets.menu_pictures && bare.noises[0].file == g_assets.noises[0].file);

    g_answer = ORW_E_INVALID;
    std::uint32_t weapon = 0;
    CHECK(shock::register_weapon(framework, BalanceMode::Rac2, g_assets, g_game, blaster, weapon) == ORW_E_INVALID && weapon == 0);
    return report();
}
