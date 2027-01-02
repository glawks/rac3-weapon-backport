// SPDX-License-Identifier: GPL-3.0-or-later
// What the N60 Storm tells the framework in both balance modes, and its trigger.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "weapons/n60_storm/n60_storm.hpp"

using rac3::BalanceMode;
using rac3::Vec;
namespace storm = rac3::n60_storm;

namespace {

orw_weapon_desc g_seen{};
std::int32_t g_answer = ORW_OK;
orw_trigger_fn g_trigger = nullptr;
void* g_user = nullptr;
storm::Assets g_assets = storm::own_assets();

struct FakeGame final : storm::Game, storm::Field {
    bool in_play = true, may = true, there = true, eye = false, foe = false;
    int ammo = 0, asked = 0, shots = 0, held_poses = 0, marks = 0;
    rac3::Cone cone{};

    bool playing() override { return in_play; }
    void hide_stock_targeting() override { ++asked; }
    bool may_fire() override { return ++asked, may; }
    bool aiming() override { return ++asked, eye; }
    bool stance(std::size_t level, storm::Stance& out) override {
        ++asked;
        out.gun = {500, 500, 101}, out.x = {0, 0, 1}, out.y = {-1, 0, 0}, out.z = {0, 1, 0}, out.aim = {1, 0, 0};
        for (std::size_t i = 0; i < 2; ++i) {
            const Vec m = storm::muzzles_of(level)[i];
            out.muzzles[i] = out.gun + out.x * m.x + out.y * m.y + out.z * m.z;
        }
        return there;
    }
    bool target(Vec, const rac3::Cone& c, rac3::Candidate& found) override {
        ++asked, cone = c;
        found = {{3, 7}, {510, 510, 101}, 0.5f, false, 10.0f};
        return foe;
    }
    void mark(const rac3::Candidate&) override { ++marks; }
    storm::Field& field() override { return *this; }
    void fired() override { ++shots; }
    void hold_firing_pose() override { ++held_poses; }

    bool shot(Vec, Vec, rac3::Contact&) override { return ++asked, false; }
    std::vector<rac3::Body> bodies() override { return ++asked, std::vector<rac3::Body>{}; }
    std::uint32_t identity(int) override { return 0; }
    std::vector<rac3::Candidate> enemies() override { return {}; }
    bool aim(rac3::Target, Vec&) override { return false; }
    bool follow(rac3::Target, Vec&) override { return false; }
    void hurt(const rac3::Body&, float, Vec, Vec) override {}
    bool spend() override { return ammo > 0 && ammo-- > 0; }
    void noise(storm::Noise) override {}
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
    storm::Storm gun(false);
    orw_service_v1 framework{};
    framework.size = sizeof framework;
    framework.register_weapon = fake_register;

    for (const BalanceMode mode : {BalanceMode::Rac3, BalanceMode::Rac2}) {
        std::uint32_t weapon = 0;
        CHECK(storm::register_weapon(framework, mode, g_assets, g_game, gun, weapon) == ORW_OK && weapon == 9);
        const orw_weapon_desc& d = g_seen;
        CHECK(d.size == sizeof d && std::string(d.id) == "rac3-weapons/n60_storm" && std::string(d.page_group) == "RaC3");
        CHECK(std::string(d.name) == "N60 Storm" && std::string(d.level_name[4]) == "N90 Hurricane" && d.level_name[3] == nullptr);
        CHECK(d.look == 30 && d.flags == (ORW_FIRE_CUSTOM | ORW_FLAG_DRY_FIRE));
        CHECK(d.level_count == 5 && d.max_ammo == 150 && d.level_max_ammo[1] == 175 && d.level_max_ammo[4] == 300 && d.starting_ammo == 150);
        CHECK(d.level_xp[0] == 200 * 32 && d.level_xp[3] == 5500 * 32 && d.pickup_ammo == 15);
        const bool rac3_mode = mode == BalanceMode::Rac3;
        CHECK(d.price == 15000 && d.ammo_price == 2 && d.vendor_planet == 0);
        const float damage[2][5] = {{2, 2.5f, 3, 3.5f, 5}, {1.5f, 1.75f, 2, 2.5f, 3.5f}};
        CHECK(std::equal(damage[rac3_mode], damage[rac3_mode] + 5, storm::balance(mode).damage.begin()));
        CHECK(std::filesystem::exists(g_assets.bullet.mesh) && std::string(d.description).size() < 240 && d.menu_model_source == nullptr && d.level_model_source[0] == nullptr);
        for (const char* file : {d.icon_picture, d.level_menu_picture[0], d.level_menu_picture[4]}) CHECK(std::filesystem::exists(file));
        for (const storm::Clip& c : g_assets.noises) CHECK(std::filesystem::exists(c.file) && c.range > 0.0f);
    }

    // In a menu nothing of the game is asked.
    g_game.ammo = 150, g_game.in_play = false;
    press(60, true, 1);
    CHECK(g_game.asked == 0 && g_game.ammo == 150 && gun.bullets().empty());
    g_game.in_play = true;
    press(28, true, 1);
    CHECK(g_game.shots == 2 && g_game.ammo == 148 && g_game.held_poses == 28 && g_game.marks == 0 && gun.bullets().size() == 2);
    CHECK(g_game.cone.range == 35.0f && g_game.cone.near > g_game.cone.far && !g_game.cone.all_round);
    // From one muzzle and then the other, straight ahead.
    CHECK(gun.bullets()[0].at.y > 500.1f && gun.bullets()[1].at.y < 499.9f && gun.bullets()[0].velocity.y == 0.0f);
    // At the enemy it points at, which is marked, but not while he aims himself.
    press(1, false, 5);
    g_game.foe = true;
    press(1, true, 5);
    CHECK(g_game.shots == 3 && g_game.marks == 1 && gun.bullets()[2].velocity.y > 0.5f && gun.bullets()[2].target.slot == 3);
    g_game.eye = true;
    press(1, false, 5);
    CHECK(g_game.marks == 1);
    g_game.there = false;
    press(30, true, 1);
    CHECK(g_game.shots == 3);

    storm::Assets assets = storm::own_assets();
    assets.guns[0].model = "v1", assets.guns[0].whole = "whole", assets.guns[0].scale = 0.5f, assets.guns[4].model = "v5";
    const orw_weapon_desc d = storm::describe(BalanceMode::Rac2, assets);
    CHECK(std::string(d.level_model_source[4]) == "v5" && d.level_model_scale[0] == 0.5f && std::string(d.menu_model_source) == "whole");

    // Without RAC3's files everything is the mod's own.
    int parts = 0;
    const std::filesystem::path nowhere = std::filesystem::temp_directory_path() / "rac3-weapons-no-such-folder";
    const storm::Assets bare = storm::rac3_assets(nowhere, nowhere, [&](const std::string&) { ++parts; });
    CHECK(parts == 9 && bare.bullet.mesh == g_assets.bullet.mesh && bare.guns[0].model.empty() && bare.icon == g_assets.icon && bare.description == g_assets.description);
    CHECK(bare.menu_pictures == g_assets.menu_pictures && bare.noises[0].file == g_assets.noises[0].file);

    g_answer = ORW_E_INVALID;
    std::uint32_t weapon = 0;
    CHECK(storm::register_weapon(framework, BalanceMode::Rac2, g_assets, g_game, gun, weapon) == ORW_E_INVALID && weapon == 0);
    return report();
}
