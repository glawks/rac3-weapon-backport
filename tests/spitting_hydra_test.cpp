// SPDX-License-Identifier: GPL-3.0-or-later
// What the Spitting Hydra tells the framework in both balance modes, and its trigger.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "weapons/spitting_hydra/spitting_hydra.hpp"

using rac3::BalanceMode;
using rac3::Vec;
namespace hydra = rac3::spitting_hydra;

namespace {

orw_weapon_desc g_seen{};
std::int32_t g_answer = ORW_OK;
orw_trigger_fn g_trigger = nullptr;
void* g_user = nullptr;
hydra::Assets g_assets = hydra::own_assets();

struct FakeGame final : hydra::Game, hydra::Field, rac3::Particles {
    bool in_play = true, may = true, there = true;
    int ammo = 0, asked = 0, posed = 0, held_poses = 0, shakes = 0;

    bool playing() override { return in_play; }
    void hide_stock_targeting() override { ++asked; }
    bool may_fire() override { return ++asked, may; }
    bool stance(std::size_t, hydra::Stance& out) override {
        ++asked;
        out = {{501, 500, 101}, {500, 500, 101}, {500, 500, 101}, {1, 0, 0}, {0, 0, 1}, {500, 500, 100}, {494, 500, 103}, false};
        return there;
    }
    hydra::Field& field() override { return *this; }
    rac3::Particles& particles() override { return *this; }
    void start_firing_pose() override { ++posed; }
    void hold_firing_pose() override { ++held_poses; }
    void shake() override { ++shakes; }

    std::vector<rac3::Candidate> ahead(Vec, Vec) override { return ++asked, std::vector<rac3::Candidate>{}; }
    bool near(Vec, Vec, rac3::Candidate&) override { return ++asked, false; }
    bool holds(rac3::Target, Vec&) override { return false; }
    bool aim(rac3::Target, Vec&) override { return false; }
    bool shot(Vec, Vec, rac3::Contact&) override { return ++asked, false; }
    bool wall(Vec, Vec, Vec&) override { return ++asked, false; }
    std::vector<rac3::Body> bodies() override { return {}; }
    std::uint32_t identity(int) override { return 0; }
    void hurt(const rac3::Body&, float, Vec, Vec) override {}
    bool spend() override { return ammo > 0 && ammo-- > 0; }
    void noise(hydra::Noise) override {}

    void add(const rac3::Ember&) override {}
    void add(const rac3::Fade&) override {}
    void add(const rac3::Flame&) override {}
    void add(const rac3::Flare&) override {}
    void add(const rac3::Streak&) override {}
    void add(const rac3::Dome&) override {}
    void add(const rac3::Debris&) override {}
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
    hydra::Storm storm(false);
    orw_service_v1 framework{};
    framework.size = sizeof framework;
    framework.register_weapon = fake_register;

    for (const BalanceMode mode : {BalanceMode::Rac3, BalanceMode::Rac2}) {
        std::uint32_t weapon = 0;
        CHECK(hydra::register_weapon(framework, mode, g_assets, g_game, storm, weapon) == ORW_OK && weapon == 9);
        const orw_weapon_desc& d = g_seen;
        CHECK(d.size == sizeof d && std::string(d.id) == "rac3-weapons/spitting_hydra" && std::string(d.page_group) == "RaC3");
        CHECK(std::string(d.name) == "Spitting Hydra" && std::string(d.level_name[4]) == "Tempest" && d.level_name[3] == nullptr);
        CHECK(d.look == 30 && d.flags == (ORW_FIRE_CUSTOM | ORW_FLAG_DRY_FIRE));
        CHECK(d.level_count == 5 && d.max_ammo == 15 && d.level_max_ammo[4] == 15 && d.starting_ammo == 15);
        CHECK(d.level_xp[0] == 300 * 32 && d.level_xp[3] == 3000 * 32);
        const bool rac3_mode = mode == BalanceMode::Rac3;
        CHECK(d.price == (rac3_mode ? 40000 : 27000) && d.ammo_price == 5 && d.vendor_planet == 4);
        const float damage[2][5] = {{3, 4, 5, 6, 7}, {10, 12, 14, 16, 20}};
        CHECK(std::equal(damage[rac3_mode], damage[rac3_mode] + 5, hydra::balance(mode).damage.begin()));
        CHECK(std::string(d.description).size() < 240 && d.menu_model_source == nullptr && d.level_model_source[0] == nullptr);
        for (const char* file : {d.icon_picture, d.level_menu_picture[0], d.level_menu_picture[4]}) CHECK(std::filesystem::exists(file));
        for (const hydra::Clip& c : g_assets.noises) CHECK(std::filesystem::exists(c.file) && c.range > 0.0f);
    }

    // In a menu nothing of the game is asked.
    g_game.ammo = 5, g_game.in_play = false;
    press(60, true, 5);
    CHECK(g_game.asked == 0 && storm.charge() == 0);
    g_game.in_play = true;
    press(30, true, 5);
    CHECK(storm.charge() == 30 && g_game.posed == 0);
    press(1, false, 5);
    CHECK(g_game.ammo == 4 && g_game.posed == 1 && g_game.shakes == 1 && g_game.held_poses == 1);
    press(60, false, 5);
    CHECK(!storm.firing() && g_game.posed == 1 && g_game.held_poses == 39);
    g_game.there = false;
    press(30, true, 1);
    CHECK(storm.charge() == 0);

    hydra::Assets assets = hydra::own_assets();
    assets.guns[0].model = "v1", assets.guns[0].whole = "whole", assets.guns[0].scale = 0.5f, assets.guns[4].model = "v5";
    const orw_weapon_desc d = hydra::describe(BalanceMode::Rac2, assets);
    CHECK(std::string(d.level_model_source[4]) == "v5" && d.level_model_scale[0] == 0.5f && std::string(d.menu_model_source) == "whole");

    // Without RAC3's files everything is the mod's own.
    int parts = 0;
    const std::filesystem::path nowhere = std::filesystem::temp_directory_path() / "rac3-weapons-no-such-folder";
    const hydra::Assets bare = hydra::rac3_assets(nowhere, nowhere, [&](const std::string&) { ++parts; });
    CHECK(parts == 8 && bare.guns[0].model.empty() && bare.icon == g_assets.icon && bare.description == g_assets.description);
    CHECK(bare.menu_pictures == g_assets.menu_pictures && bare.noises[0].file == g_assets.noises[0].file);

    g_answer = ORW_E_INVALID;
    std::uint32_t weapon = 0;
    CHECK(hydra::register_weapon(framework, BalanceMode::Rac2, g_assets, g_game, storm, weapon) == ORW_E_INVALID && weapon == 0);
    return report();
}
