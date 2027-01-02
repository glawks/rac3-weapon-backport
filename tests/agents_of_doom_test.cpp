// SPDX-License-Identifier: GPL-3.0-or-later
// What the Agents of Doom tell the framework in both balance modes, and their glove's trigger.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <string>

#include "shared/landing.hpp"
#include "weapons/agents_of_doom/agents.hpp"
#include "weapons/agents_of_doom/agents_of_doom.hpp"

using rac3::BalanceMode;
using rac3::Vec;
namespace doom = rac3::agents_of_doom;

namespace {

orw_weapon_desc g_seen{};
orw_trigger_fn g_trigger = nullptr;
void* g_user = nullptr;
doom::Assets g_assets = doom::own_assets();

struct FakeGame final : doom::Game {
    bool in_play = true, may = true, there = true, eye = false, places = true;
    int ammo = 0, asked = 0, swings = 0, stops = 0, pods = 0, deployed = 0, clicks = 0, landings = 0, poses = 0;
    std::size_t agents = 0;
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
    std::size_t out() override { return agents; }
    void show_landing(Vec, Vec velocity, float) override { ++landings, marked = velocity; }
    void swing() override { ++swings; }
    void stop_swinging() override { ++stops; }
    bool spend() override { return ammo > 0 && ammo-- > 0; }
    bool deploy(std::size_t level) override {
        CHECK(level >= 3);
        if (places) ++deployed;
        return places;
    }
    void throw_pod(Vec at, Vec velocity) override { ++pods, from = at, thrown = velocity; }
    void click(Vec) override { ++clicks; }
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
    doom::Thrower thrower(doom::Pace{false}), pal(doom::Pace{true});
    orw_service_v1 framework{};
    framework.size = sizeof framework;
    framework.register_weapon = fake_register;
    std::uint32_t weapon = 0;

    for (const BalanceMode mode : {BalanceMode::Rac3, BalanceMode::Rac2}) {
        CHECK(doom::register_weapon(framework, mode, g_assets, g_game, thrower, weapon) == ORW_OK && weapon == 9);
        const orw_weapon_desc& d = g_seen;
        CHECK(d.size == sizeof d && std::string(d.id) == "rac3-weapons/agents_of_doom" && std::string(d.page_group) == "RaC3");
        CHECK(std::string(d.name) == "Agents of Doom" && std::string(d.level_name[4]) == "Agents of Dread" && d.level_name[3] == nullptr);
        CHECK(d.look == 30 && d.flags == (ORW_FIRE_CUSTOM | ORW_FLAG_DRY_FIRE));
        CHECK(d.level_count == 5 && d.max_ammo == 6 && d.level_max_ammo[1] == 6 && d.level_max_ammo[2] == 8 && d.level_max_ammo[4] == 8 && d.starting_ammo == 6);
        CHECK(d.level_xp[0] == 400 * 32 && d.level_xp[3] == 10400 * 32 && d.pickup_ammo == 1);
        CHECK(d.price == 60000 && d.ammo_price == 75 && d.vendor_planet == 0);
        const float damage[2][5] = {{4, 5.5f, 7.5f, 8.5f, 10}, {12, 16, 22, 25, 30}};
        CHECK(std::equal(damage[mode == BalanceMode::Rac3], damage[mode == BalanceMode::Rac3] + 5, doom::balance(mode).damage.begin()));
        CHECK(std::string(d.description).size() < 240 && std::filesystem::exists(d.model_source) && std::filesystem::exists(d.menu_model_source) && d.model_scale == 1.0f);
        for (const char* file : {d.icon_picture, d.level_menu_picture[0], d.level_menu_picture[4]}) CHECK(std::filesystem::exists(file));
        for (const doom::Sound& s : g_assets.sounds) CHECK(!s.files.empty() && std::filesystem::exists(s.files[0]) && s.range > 0.0f);
        for (const doom::Shape* s : {&g_assets.pod, &g_assets.rocket, &g_assets.agents[0], &g_assets.agents[1], &g_assets.agents[2]}) CHECK(std::filesystem::exists(s->mesh));
    }

    // In a menu nothing of the game is asked.
    g_game.ammo = 6, g_game.in_play = false;
    press(60, true, 1);
    CHECK(g_game.asked == 0 && g_game.swings == 0 && g_game.ammo == 6);
    g_game.in_play = true;

    // One throw for a press, 20 ticks after it, and the next not before 45.
    press(20, true, 1);
    CHECK(g_game.poses == 19);  // all the while after the tick it starts in
    CHECK(g_game.swings == 1 && g_game.pods == 0 && g_game.ammo == 6 && g_game.landings == 20);
    press(1, false, 1);
    CHECK(g_game.pods == 1 && g_game.ammo == 5 && g_game.stops == 1 && g_game.from.z == 101.0f);
    CHECK(length(g_game.thrown) <= 20.0f / 60.0f + 1e-4f);
    press(22, false, 1), press(1, true, 1);
    CHECK(g_game.swings == 1);
    press(1, false, 1), press(1, true, 1);
    CHECK(g_game.swings == 2);
    press(60, true, 1);
    CHECK(g_game.pods == 2 && g_game.swings == 2);

    // It comes down 4.5 ahead, and 11 in first person, where the first throw has to wait.
    for (const bool eye : {false, true}) {
        g_game.eye = eye;
        press(1, false, 1);
        Vec at, normal;
        const auto floor = [](Vec a, Vec b, rac3::Contact& c) {
            if (b.z > 100.0f) return false;
            c = {a + (b - a) * ((a.z - 100.0f) / (a.z - b.z)), -1, {0, 0, 1}};
            return true;
        };
        CHECK(rac3::find_landing({500, 500.3f, 101}, g_game.marked, doom::kPodGravity, {500, 500, 100}, floor, at, normal));
        CHECK(std::fabs((at.x - 500.0f) / 0.94f - (eye ? 11.0f : 4.5f)) < 0.4f);
    }
    const int before = g_game.swings;
    press(37, false, 1), press(1, true, 1);
    CHECK(g_game.swings == before);
    press(1, false, 1), press(1, true, 1);
    CHECK(g_game.swings == before + 1);
    g_game.eye = false;
    press(60, false, 1);

    // With the glove away a swing throws nothing.
    int pods = g_game.pods;
    press(10, true, 1);
    thrower.put_away();
    press(60, false, 1);
    CHECK(g_game.pods == pods);

    // From V4 on they come out beside him while there is a place, and out of a pod otherwise.
    g_game.ammo = 8;
    press(60, true, 4);
    CHECK(g_game.deployed == 1 && g_game.pods == pods && g_game.ammo == 7);
    g_game.places = false;
    press(60, true, 5);
    CHECK(g_game.deployed == 1 && g_game.pods == pods + 1 && g_game.ammo == 6);

    // No more than eight, and none without a round: it clicks, and marks nothing.
    g_game.landings = 0, g_game.agents = doom::kMostAgents;
    press(60, true, 5);
    CHECK(g_game.clicks == 1 && g_game.ammo == 6 && g_game.landings == 0);
    g_game.agents = 0, g_game.ammo = 0;
    press(60, true, 5);
    CHECK(g_game.clicks == 2 && g_game.landings == 0);

    // PAL has its own times.
    CHECK(doom::register_weapon(framework, BalanceMode::Rac2, g_assets, g_game, pal, weapon) == ORW_OK);
    g_game.ammo = 6, pods = g_game.pods;
    press(17, true, 1);
    CHECK(g_game.pods == pods);
    press(1, true, 1);
    CHECK(g_game.pods == pods + 1);
    return report();
}
