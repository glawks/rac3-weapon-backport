// SPDX-License-Identifier: GPL-3.0-or-later
// What the Plasma Whip tells the framework in both balance modes, and its button.
#include "check.hpp"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <string>

#include "weapons/plasma_whip/plasma_whip.hpp"

using rac3::BalanceMode;
namespace whip = rac3::plasma_whip;

namespace {

orw_weapon_desc g_seen{};
orw_trigger_fn g_trigger = nullptr;
void* g_user = nullptr;
whip::Assets g_assets = whip::own_assets();

struct FakeGame final : whip::Game {
    bool in_play = true, away = false;
    int ammo = 0, asked = 0, swings = 0, slams = 0, tosses = 0, looks = 0, swishes = 0, clicks = 0;
    whip::Stance now;

    bool playing() override { return in_play; }
    void hide_stock_targeting() override { ++asked; }
    whip::Stance stance() override { return ++asked, now; }
    bool thrown() override { return away; }
    bool spend() override { return ammo > 0 && ammo-- > 0; }
    void strike(whip::State how) override { ++(how == whip::kSlam ? slams : swings); }
    void toss(bool looking) override { ++tosses, looks += looking; }
    void swish(std::size_t) override { ++swishes; }
    void click() override { ++clicks; }
} g_game;

std::int32_t fake_register(const orw_weapon_desc* desc, orw_trigger_fn trigger, void* user, std::uint32_t* out) {
    g_seen = *desc, g_trigger = trigger, g_user = user, *out = 9;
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
    whip::Handler handler(false);
    orw_service_v1 framework{};
    framework.size = sizeof framework;
    framework.register_weapon = fake_register;

    for (const BalanceMode mode : {BalanceMode::Rac3, BalanceMode::Rac2}) {
        std::uint32_t weapon = 0;
        CHECK(whip::register_weapon(framework, mode, g_assets, g_game, handler, weapon) == ORW_OK && weapon == 9);
        const orw_weapon_desc& d = g_seen;
        CHECK(d.size == sizeof d && std::string(d.id) == "rac3-weapons/plasma_whip" && std::string(d.page_group) == "RaC3");
        CHECK(std::string(d.name) == "Plasma Whip" && std::string(d.level_name[4]) == "Quantum Whip" && d.level_name[3] == nullptr);
        CHECK(d.look == 30 && d.flags == (ORW_FIRE_CUSTOM | ORW_FLAG_DRY_FIRE));
        CHECK(d.level_count == 5 && d.max_ammo == 25 && d.level_max_ammo[2] == 35 && d.level_max_ammo[4] == 50 && d.starting_ammo == 25);
        CHECK(d.level_xp[0] == 200 * 32 && d.level_xp[3] == 6100 * 32 && d.pickup_ammo == 3);
        CHECK(d.price == 7500 && d.ammo_price == 3 && d.vendor_planet == 0);
        const float damage[2][5] = {{3, 4, 5.5f, 7.5f, 10}, {2, 2.5f, 3.5f, 5, 7}};
        CHECK(std::equal(damage[mode == BalanceMode::Rac3], damage[mode == BalanceMode::Rac3] + 5, whip::balance(mode).damage.begin()));
        CHECK(std::string(d.description).size() < 240 && std::string(d.level_model_source[4]) == d.menu_model_source && d.level_model_scale[0] == 1.0f);
        for (const char* file : {d.icon_picture, d.level_menu_picture[0], d.level_menu_picture[4], d.level_model_source[0], g_assets.link.mesh.c_str(), g_assets.tip.mesh.c_str()}) CHECK(std::filesystem::exists(file));
        for (const whip::Sound& s : g_assets.sounds) CHECK(std::filesystem::exists(s.file) && s.range > 0.0f);
    }

    // In a menu nothing of the game is asked.
    g_game.ammo = 25, g_game.in_play = false;
    press(60, true);
    CHECK(g_game.asked == 0 && g_game.ammo == 25 && g_game.swings == 0);
    g_game.in_play = true;

    // A swing at a press and no more while it is held.
    press(30, true);
    CHECK(g_game.swings == 1 && g_game.ammo == 24 && g_game.swishes == 1);
    // The next one after a press in the middle of it, once its animation is far enough.
    g_game.now.state = whip::kCombo, g_game.now.mode = whip::kModeAttack, g_game.now.frame = 15;
    press(3, true);
    CHECK(g_game.swings == 1 && g_game.swishes == 1);
    g_game.now.frame = 23;
    press(1, false);
    CHECK(g_game.swings == 2 && g_game.ammo == 23);
    press(20, false);
    CHECK(g_game.swings == 2);
    // A press too long ago is forgotten, and none counts while the last animation blends.
    g_game.now.frame = 12, g_game.now.swing = 0;
    press(1, true), press(10, false);
    g_game.now.frame = 23;
    press(5, false);
    CHECK(g_game.swings == 2);
    g_game.now.changing = true;
    press(2, true);
    CHECK(g_game.swings == 2);
    g_game.now.changing = false, g_game.now.throw_button = true;
    press(1, true);
    CHECK(g_game.swings == 2 && g_game.tosses == 1);
    // Nothing while the handle is away.
    g_game.away = true;
    press(30, true);
    CHECK(g_game.swings == 2 && g_game.tosses == 1 && g_game.ammo == 22);
    g_game.away = false;

    // R1 throws it, and so does first person after a moment.
    g_game.now = {}, g_game.now.throw_button = true;
    press(30, true);
    CHECK(g_game.tosses == 2 && g_game.looks == 0);
    g_game.now = {}, g_game.now.state = whip::kLookWithWeapon, g_game.now.looking = true, g_game.now.timer = 20;
    press(30, true);
    CHECK(g_game.tosses == 2 && g_game.swings == 3);
    g_game.now.timer = 21;
    press(30, true);
    CHECK(g_game.tosses == 3 && g_game.looks == 1);

    // In the air a slam, unless the ground is near or he has only just jumped.
    g_game.now = {}, g_game.now.state = whip::kJump, g_game.now.mode = whip::kModeJump, g_game.now.above_ground = 2, g_game.now.timer = 10;
    press(30, true);
    CHECK(g_game.slams == 0);
    g_game.now.timer = 11;
    press(30, true);
    CHECK(g_game.slams == 1);
    g_game.now.falling = true, g_game.now.above_ground = 0.5f;
    press(30, true);
    CHECK(g_game.slams == 1 && g_game.swings == 4);
    g_game.now.above_ground = 2, g_game.now.rail_near = true;
    press(30, true);
    CHECK(g_game.slams == 1 && g_game.swings == 4);
    g_game.now.rail_near = false, g_game.now.state = whip::kDoubleJump, g_game.now.frame = 32;
    press(30, true);
    CHECK(g_game.slams == 1);
    g_game.now.frame = 33;
    press(30, true);
    CHECK(g_game.slams == 2);

    // Not where he cannot use it, and a click without ammo.
    g_game.now = {}, g_game.now.hands_full = true;
    press(30, true);
    g_game.now.hands_full = false, g_game.now.looks_through = true;
    press(30, true);
    g_game.now.looks_through = false, g_game.now.slipping = true;
    press(30, true);
    CHECK(g_game.swings == 4);
    g_game.now = {}, g_game.ammo = 0;
    press(30, true);
    CHECK(g_game.swings == 4 && g_game.clicks == 1);
    return report();
}
