// SPDX-License-Identifier: GPL-3.0-or-later
// What the Suck Cannon tells the framework in both balance modes, and its trigger.
#include "check.hpp"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <string>

#include "weapons/suck_cannon/suck_cannon.hpp"

using rac3::BalanceMode;
namespace cannon = rac3::suck_cannon;

namespace {

orw_weapon_desc g_seen{};
orw_trigger_fn g_trigger = nullptr;
void* g_user = nullptr;
cannon::Assets g_assets = cannon::own_assets();

struct FakeGame final : cannon::Game {
    bool in_play = true, may = true, coming = false;
    std::size_t inside = 0;
    int asked = 0, sucks = 0, starts = 0, grabs = 0, bolts = 0, aims = 0, shots = 0;

    bool playing() override { return in_play; }
    void hide_stock_targeting() override { ++asked; }
    bool may_fire() override { return ++asked, may; }
    std::size_t held() override { return ++asked, inside; }
    bool reeling() override { return ++asked, coming; }
    void suck(bool first, bool draws_bolts, bool looks) override { ++sucks, starts += first, bolts += draws_bolts, grabs += looks; }
    void aim() override { ++aims; }
    bool shoot() override { return inside > 0 && (--inside, ++shots, true); }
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
        t.weapon = 9, t.held = held, t.pressed = held && i == 0, t.level = 1;
        g_trigger(g_user, &t);
    }
}

}  // namespace

int main() {
    orw_service_v1 framework{};
    framework.size = sizeof framework;
    framework.register_weapon = fake_register;

    for (const BalanceMode mode : {BalanceMode::Rac3, BalanceMode::Rac2}) {
        cannon::Handler handler(false);
        std::uint32_t weapon = 0;
        CHECK(cannon::register_weapon(framework, mode, g_assets, g_game, handler, weapon) == ORW_OK && weapon == 9);
        const orw_weapon_desc& d = g_seen;
        CHECK(d.size == sizeof d && std::string(d.id) == "rac3-weapons/suck_cannon" && std::string(d.page_group) == "RaC3");
        CHECK(std::string(d.name) == "Suck Cannon" && std::string(d.level_name[4]) == "Vortex Cannon" && d.level_name[3] == nullptr);
        CHECK(d.look == 30 && d.flags == (ORW_FIRE_CUSTOM | ORW_FLAG_DRY_FIRE));
        CHECK(d.level_count == 5 && d.max_ammo == 10 && d.level_max_ammo[1] == 12 && d.level_max_ammo[4] == 20 && d.starting_ammo == 0);
        CHECK(d.level_xp[0] == 200 * 32 && d.level_xp[3] == 4000 * 32 && d.price == 8000 && d.ammo_price == 0 && d.vendor_planet == 0);
        const float damage[2][5] = {{3.5f, 4.5f, 5.5f, 7.5f, 10}, {10, 13, 16, 22, 30}};
        CHECK(std::equal(damage[mode == BalanceMode::Rac3], damage[mode == BalanceMode::Rac3] + 5, cannon::balance(mode).damage.begin()));
        CHECK(std::filesystem::exists(g_assets.crate.mesh) && std::string(d.description).size() < 240 && d.menu_model_source == nullptr);
        for (const char* file : {d.icon_picture, d.level_menu_picture[0], d.level_menu_picture[4]}) CHECK(std::filesystem::exists(file));
        for (const cannon::Sound& s : g_assets.sounds) CHECK(std::filesystem::exists(s.file) && s.range > 0.0f);
    }

    for (const bool pal : {false, true}) {
        cannon::Handler handler(pal);
        std::uint32_t weapon = 0;
        CHECK(cannon::register_weapon(framework, BalanceMode::Rac2, g_assets, g_game, handler, weapon) == ORW_OK);
        g_game = FakeGame{};
        // In a menu nothing of the game is asked.
        g_game.in_play = false;
        press(60, true);
        CHECK(g_game.asked == 0 && g_game.sucks == 0);
        g_game.in_play = true;

        // Holding fire sucks, and after a third of a second it takes something every fourth tick.
        const int wait = pal ? 17 : 20;
        press(wait - 1, true);
        CHECK(g_game.sucks == wait - 1 && g_game.starts == 1 && g_game.grabs == 0 && g_game.bolts == 0);
        press(40, true);
        CHECK(g_game.grabs == 10 && g_game.bolts == 40);
        // What it takes meanwhile does not make it shoot before fire is let go.
        g_game.inside = 3;
        press(40, true);
        CHECK(g_game.shots == 0 && g_game.aims == 0);
        // Nor while something is still on its way.
        g_game.coming = true;
        press(5, false);
        const int sucked = g_game.sucks;
        press(1, true);
        CHECK(g_game.shots == 0 && g_game.sucks == sucked + 1);
        g_game.coming = false;
        press(1, false);
        // One after the other, half a second apart, until it is empty. Then it sucks again.
        press(1, true);
        CHECK(g_game.shots == 1 && g_game.aims == 2);
        press(pal ? 24 : 29, true);
        CHECK(g_game.shots == 1);
        press(1, true);
        CHECK(g_game.shots == 2);
        press(60, true);
        CHECK(g_game.shots == 3);
        const int before = g_game.sucks;
        press(2, true);
        CHECK(g_game.sucks == before + 2);
        // Not where guns do not fire.
        g_game.may = false;
        press(30, true);
        CHECK(g_game.sucks == before + 2);
    }
    return report();
}
