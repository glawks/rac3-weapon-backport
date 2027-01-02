// SPDX-License-Identifier: GPL-3.0-or-later
// What the Holo Shield Glove tells the framework in both balance modes, and its trigger.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <string>

#include "shared/landing.hpp"
#include "weapons/holo_shield/holo_shield.hpp"
#include "weapons/holo_shield/shields.hpp"

using rac3::BalanceMode;
using rac3::Vec;
namespace holo = rac3::holo_shield;

namespace {

orw_weapon_desc g_seen{};
orw_trigger_fn g_trigger = nullptr;
void* g_user = nullptr;
holo::Assets g_assets = holo::own_assets();

struct FakeGame final : holo::Game {
    bool in_play = true, may = true, there = true, eye = false, flat = true;
    int ammo = 0, asked = 0, swings = 0, stops = 0, thrown_ones = 0, landings = 0, poses = 0;
    int signs[3] = {};
    std::size_t shields = 0;
    Vec from{}, thrown{}, marked{};

    bool playing() override { return in_play; }
    void hide_stock_targeting() override { ++asked; }
    void hold_as_a_glove() override { ++asked; }
    void hold_firing_pose() override { ++poses; }
    bool may_fire() override { return ++asked, may; }
    bool aiming() override { return ++asked, eye; }
    bool hand(Vec& at) override { return ++asked, at = {500, 500.3f, 101}, there; }
    Vec place() override { return {500, 500, 100}; }
    Vec aim() override { return {1, 0, 0}; }
    std::size_t out() override { return shields; }
    bool show_landing(Vec, Vec velocity, float) override { return ++landings, marked = velocity, flat; }
    void swing() override { ++swings; }
    void stop_swinging() override { ++stops; }
    bool spend() override { return ammo > 0 && ammo-- > 0; }
    void throw_shield(Vec at, Vec velocity) override { ++thrown_ones, from = at, thrown = velocity; }
    void sound(holo::Sign sign, Vec) override { ++signs[static_cast<int>(sign)]; }
} g_game;

std::int32_t fake_register(const orw_weapon_desc* desc, orw_trigger_fn trigger, void* user, std::uint32_t* out) {
    g_seen = *desc, g_trigger = trigger, g_user = user;
    *out = 9;
    return ORW_OK;
}

void press(int ticks, bool held, std::uint32_t level) {
    for (int i = 0; i < ticks; ++i) {
        orw_trigger t{};
        t.size = sizeof t;
        t.weapon = 9, t.held = held, t.pressed = held && i == 0, t.ammo = g_game.ammo, t.level = level;
        g_trigger(g_user, &t);
    }
}

}  // namespace

int main() {
    holo::Thrower thrower(holo::Pace{false}), pal(holo::Pace{true});
    orw_service_v1 framework{};
    framework.size = sizeof framework;
    framework.register_weapon = fake_register;
    std::uint32_t weapon = 0;

    for (const BalanceMode mode : {BalanceMode::Rac3, BalanceMode::Rac2}) {
        CHECK(holo::register_weapon(framework, mode, g_assets, g_game, thrower, weapon) == ORW_OK && weapon == 9);
        const orw_weapon_desc& d = g_seen;
        CHECK(d.size == sizeof d && std::string(d.id) == "rac3-weapons/holo_shield" && std::string(d.page_group) == "RaC3");
        CHECK(std::string(d.name) == "Holo Shield Glove" && std::string(d.level_name[4]) == "Ultrashield Launcher" && d.level_name[3] == nullptr);
        CHECK(d.look == 30 && d.flags == (ORW_FIRE_CUSTOM | ORW_FLAG_DRY_FIRE));
        CHECK(d.level_count == 5 && d.max_ammo == 8 && d.level_max_ammo[1] == 8 && d.level_max_ammo[2] == 10 && d.level_max_ammo[4] == 12 && d.starting_ammo == 8);
        CHECK(d.level_xp[0] == 150 * 32 && d.level_xp[3] == 4650 * 32 && d.pickup_ammo == 1);
        CHECK(d.price == 30000 && d.ammo_price == 20 && d.vendor_planet == 0);
        const float damage[2][5] = {{3.5f, 5, 6.5f, 8.5f, 10}, {10, 15, 20, 25, 30}};
        CHECK(std::equal(damage[mode == BalanceMode::Rac3], damage[mode == BalanceMode::Rac3] + 5, holo::balance(mode).damage.begin()) && holo::balance(mode).hits == 4);
        CHECK(std::string(d.description).size() < 240 && std::filesystem::exists(d.model_source) && std::filesystem::exists(d.menu_model_source) && d.model_scale == 1.0f);
        CHECK(d.level_model_source[0] == nullptr && std::filesystem::exists(d.level_model_source[4]) && d.level_model_scale[4] == 1.0f);
        for (const char* file : {d.icon_picture, d.level_menu_picture[0], d.level_menu_picture[4]}) CHECK(std::filesystem::exists(file));
        for (const holo::Sound& s : g_assets.sounds) CHECK(!s.files.empty() && std::filesystem::exists(s.files[0]) && s.range > 0.0f);
        CHECK(std::filesystem::exists(g_assets.shield.mesh));
    }

    // In a menu nothing of the game is asked.
    g_game.ammo = 8, g_game.in_play = false;
    press(60, true, 1);
    CHECK(g_game.asked == 0 && g_game.swings == 0 && g_game.ammo == 8);
    g_game.in_play = true;

    // A press takes a round and swings, and throws 20 ticks later. The next one comes 60 after that.
    press(20, true, 1);
    CHECK(g_game.poses == 19 && g_game.swings == 1 && g_game.thrown_ones == 0 && g_game.ammo == 7 && g_game.landings == 20 && g_game.signs[1] == 1);
    press(1, false, 1);
    CHECK(g_game.thrown_ones == 1 && g_game.stops == 1 && g_game.from.z == 101.0f && g_game.landings == 20);
    CHECK(length(g_game.thrown) <= 20.0f / 60.0f + 1e-4f);
    press(59, false, 1), press(1, true, 1);
    CHECK(g_game.swings == 1);
    press(1, false, 1), press(1, true, 1);
    CHECK(g_game.swings == 2);
    press(90, true, 1);
    CHECK(g_game.thrown_ones == 2 && g_game.swings == 2);

    // It comes down 5 ahead, and 8 in first person, where the first throw has to wait.
    for (const bool eye : {false, true}) {
        g_game.eye = eye;
        press(1, false, 1);
        Vec at, normal;
        const auto floor = [](Vec a, Vec b, rac3::Contact& c) {
            if (b.z > 100.0f) return false;
            c = {a + (b - a) * ((a.z - 100.0f) / (a.z - b.z)), -1, {0, 0, 1}};
            return true;
        };
        CHECK(rac3::find_landing({500, 500.3f, 101}, g_game.marked, holo::kShieldGravity, {500, 500, 100}, floor, at, normal));
        CHECK(std::fabs((at.x - 500.0f) / 0.94f - (eye ? 8.0f : 5.0f)) < 0.4f);
    }
    const int before = g_game.swings;
    press(37, false, 1), press(1, true, 1);
    CHECK(g_game.swings == before);
    press(1, false, 1), press(1, true, 1);
    CHECK(g_game.swings == before + 1);
    g_game.eye = false;
    press(90, false, 1);

    // With the glove away a swing throws nothing.
    const int thrown = g_game.thrown_ones;
    press(10, true, 1);
    thrower.put_away();
    press(60, false, 1);
    CHECK(g_game.thrown_ones == thrown);

    // No more than four, none where it could not stand, and none without a round.
    const int ammo = g_game.ammo;
    g_game.shields = holo::kMostShields, g_game.landings = 0;
    press(60, true, 5);
    CHECK(g_game.signs[2] == 1 && g_game.ammo == ammo && g_game.landings == 0);
    g_game.shields = 0, g_game.flat = false;
    press(1, false, 5), press(60, true, 5);
    CHECK(g_game.signs[2] == 2 && g_game.ammo == ammo && g_game.landings == 61);
    g_game.flat = true, g_game.ammo = 0;
    press(1, false, 5), press(60, true, 5);
    CHECK(g_game.signs[0] == 1 && g_game.signs[2] == 2 && g_game.thrown_ones == thrown);

    // PAL has its own times.
    CHECK(holo::register_weapon(framework, BalanceMode::Rac2, g_assets, g_game, pal, weapon) == ORW_OK);
    g_game.ammo = 6;
    press(17, true, 1);
    CHECK(g_game.thrown_ones == thrown);
    press(1, true, 1);
    CHECK(g_game.thrown_ones == thrown + 1);
    return report();
}
