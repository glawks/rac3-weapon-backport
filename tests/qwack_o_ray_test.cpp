// SPDX-License-Identifier: GPL-3.0-or-later
// What the Qwack-O-Ray tells the framework in both balance modes, its trigger, whom its ray goes to, and its gauge.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "weapons/qwack_o_ray/gauge.hpp"
#include "weapons/qwack_o_ray/qwack_o_ray.hpp"

using rac3::BalanceMode;
using rac3::Target;
using rac3::Vec;
namespace qwack = rac3::qwack_o_ray;

namespace {

orw_weapon_desc g_seen{};
orw_trigger_fn g_trigger = nullptr;
void* g_user = nullptr;
qwack::Assets g_assets = qwack::own_assets();

struct FakeGame final : qwack::Game {
    bool in_play = true, may = true, eye = false;
    int asked = 0, shines = 0;
    std::vector<qwack::Pick> all;
    std::vector<int> ducks;
    Target on;
    float left = 0.0f;
    Target gone;

    bool playing() override { return in_play; }
    void hide_stock_targeting() override { ++asked; }
    bool may_fire() override { return ++asked, may; }
    bool aiming() override { return ++asked, eye; }
    bool pick(Target, qwack::Pick& best) override { return !all.empty() && (best = all.front(), true); }
    bool alive(Target t) override { return t.slot != gone.slot; }
    void shine(Target target, float part, std::size_t) override { ++shines, on = target, left = part; }
    void turn_into_a_duck(Target target, std::size_t) override { ducks.push_back(target.slot); }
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
        t.weapon = 9, t.held = held, t.pressed = held && i == 0, t.ammo = 1, t.level = level;
        g_trigger(g_user, &t);
    }
}

qwack::Pick foe(int slot, Vec at, float health = 50.0f, float radius = 0.5f) { return {{slot, 7}, at + Vec{0, 0, 1}, radius, health, health, at}; }

void choice() {
    const Vec from = {0, 0, 1}, ahead = {1, 0, 0};
    const auto sees = [](const qwack::Pick& p) { return p.target.slot != 9; };
    const auto slot = [&](const std::vector<qwack::Pick>& all, Target on = {}) {
        const qwack::Pick* const p = qwack::choose(from, ahead, ahead, all, on, sees);
        return p != nullptr ? p->target.slot : -1;
    };
    // The nearest in the cone and in sight, no further than 12 units.
    CHECK(slot({foe(1, {9, 0, 0}), foe(2, {6, 1, 0}), foe(9, {4, 0, 0}), foe(3, {3, 4, 0})}) == 2);
    CHECK(slot({foe(1, {12.5f, 0, 0})}) == -1 && slot({foe(1, {-6, 0, 0})}) == -1);
    // A wide one counts from its edge.
    CHECK(slot({foe(1, {6, 4.5f, 0})}) == -1 && slot({foe(1, {6, 4.5f, 0}, 50, 1.5f)}) == 1);
    // It stays on the one it has, but one right in front of him comes first, even further to the side.
    CHECK(slot({foe(1, {4, 0, 0}), foe(2, {8, 0, 0})}, {2, 7}) == 2);
    CHECK(slot({foe(2, {8, 0, 0}), foe(4, {1.5f, 1.7f, 0})}, {2, 7}) == 4);
}

void gauge() {
    qwack::Gauge g(qwack::Pace{false});
    CHECK(g.parts().empty());
    for (int i = 0; i < 10; ++i) g.tick(true, 0.5f);
    const auto parts = g.parts();
    CHECK(parts.size() == 6 && std::fabs(parts.back().height - 78.5f) < 0.01f && std::fabs(parts.back().y + parts.back().height - 285.0f) < 0.01f);
    for (int i = 0; i < 10; ++i) g.tick(false, 1.0f);
    CHECK(g.parts().empty());
}

}  // namespace

int main() {
    qwack::Beam beam(qwack::Pace{false}), pal(qwack::Pace{true});
    orw_service_v1 framework{};
    framework.size = sizeof framework;
    framework.register_weapon = fake_register;
    std::uint32_t weapon = 0;

    for (const BalanceMode mode : {BalanceMode::Rac2, BalanceMode::Rac3}) {
        CHECK(qwack::register_weapon(framework, mode, g_assets, g_game, beam, weapon) == ORW_OK && weapon == 9);
        const orw_weapon_desc& d = g_seen;
        CHECK(d.size == sizeof d && std::string(d.id) == "rac3-weapons/qwack_o_ray" && std::string(d.page_group) == "RaC3");
        CHECK(std::string(d.name) == "Qwack-O-Ray" && std::string(d.level_name[4]) == "Qwack-O-Blitzer" && d.level_name[3] == nullptr);
        CHECK(d.look == 30 && d.flags == (ORW_FIRE_CUSTOM | ORW_FLAG_DRY_FIRE));
        CHECK(d.level_count == 5 && d.max_ammo == 1 && d.starting_ammo == 1 && d.level_max_ammo[1] == 1 && d.level_max_ammo[4] == 1 && d.pickup_ammo == 0);
        CHECK(d.level_xp[0] == 1000 * 32 && d.level_xp[3] == 28000 * 32 && d.price == 200000 && d.ammo_price == 0 && d.vendor_planet == 0);
        const float damage[2][5] = {{16.5f, 25, 33, 41.5f, 50}, {50, 75, 100, 125, 150}};
        CHECK(std::equal(damage[mode == BalanceMode::Rac3], damage[mode == BalanceMode::Rac3] + 5, qwack::balance(mode).damage.begin()));
        CHECK(std::string(d.description).size() < 240 && d.level_model_source[0] == nullptr && d.menu_model_source == nullptr);
        for (const char* file : {d.icon_picture, d.level_menu_picture[0], d.level_menu_picture[4]}) CHECK(std::filesystem::exists(file));
        for (const qwack::Sound& s : g_assets.sounds) CHECK(std::filesystem::exists(s.file) && s.range > 0.0f);
        for (const qwack::Shape& s : g_assets.ducks) CHECK(std::filesystem::exists(s.mesh));
        CHECK(std::filesystem::exists(g_assets.egg.mesh) && std::filesystem::exists(g_assets.feather.mesh));
    }

    // In a menu nothing of the game is asked.
    g_game.in_play = false;
    press(60, true, 1);
    CHECK(g_game.asked == 0 && g_game.shines == 0);
    g_game.in_play = true;

    // With nobody there it shines all the same. RAC3 mode: 50 a second, so 50 of health last a second.
    press(5, true, 1);
    CHECK(g_game.shines == 5 && !g_game.on && g_game.left == 1.0f);
    press(1, false, 1);
    g_game.all = {foe(3, {5, 0, 0})};
    press(30, true, 1);
    CHECK(g_game.on.slot == 3 && std::fabs(g_game.left - 0.5f) < 0.01f && g_game.ducks.empty());
    press(31, true, 1);
    CHECK(g_game.ducks.size() == 1 && g_game.ducks[0] == 3);

    // Let go, it starts anew.
    press(1, false, 1), g_game.ducks.clear();
    press(40, true, 1), press(1, false, 1), press(40, true, 1);
    CHECK(g_game.ducks.empty());
    press(1, false, 1);

    // It stays on one for half a second, though another is nearer by then. One that is gone lets it go at once.
    press(5, true, 1);
    g_game.all = {foe(4, {3, 0, 0})};
    press(20, true, 1);
    CHECK(g_game.on.slot == 3);
    press(10, true, 1);
    CHECK(g_game.on.slot == 4);
    g_game.all = {foe(5, {3, 0, 0})}, g_game.gone = {4, 7};
    press(1, true, 1);
    CHECK(g_game.on.slot == 5 && g_game.ducks.empty());
    press(1, false, 1);

    // One with next to no health turns at once.
    g_game.all = {foe(6, {3, 0, 0}, 1.0f)};
    press(1, true, 1);
    CHECK(g_game.ducks.size() == 1 && g_game.ducks[0] == 6);
    press(1, false, 1);

    // In first person the ray waits, and it needs a hero who may fire.
    g_game.all.clear(), g_game.eye = true;
    const int before = g_game.shines;
    press(40, true, 1);
    CHECK(g_game.shines == before + 1);
    g_game.eye = false, g_game.may = false;
    press(10, true, 1);
    CHECK(g_game.shines == before + 1);
    g_game.may = true;

    // PAL has its own times: a second is 50 ticks.
    CHECK(qwack::register_weapon(framework, BalanceMode::Rac3, g_assets, g_game, pal, weapon) == ORW_OK);
    g_game.all = {foe(3, {5, 0, 0})}, g_game.ducks.clear();
    press(49, true, 1);
    CHECK(g_game.ducks.empty());
    press(2, true, 1);
    CHECK(g_game.ducks.size() == 1);
    choice();
    gauge();
    return report();
}
