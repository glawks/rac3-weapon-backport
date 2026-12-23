// SPDX-License-Identifier: GPL-3.0-or-later
// What the Rift Inducer tells the framework in both balance modes.
#include "check.hpp"

#include <algorithm>
#include <cstdint>
#include <string>

#include "weapons/rift_inducer/rift_inducer.hpp"

using rac3::BalanceMode;
namespace rift = rac3::rift_inducer;

namespace {

orw_weapon_desc g_seen{};
std::int32_t g_answer = ORW_OK;
orw_trigger_fn g_trigger = nullptr;
void* g_user = nullptr;
int g_shots = 0;

struct FakeGame final : rift::Game {
    int hidden = 0;
    void hide_stock_targeting() override { ++hidden; }
} g_game;

std::int32_t fake_register(const orw_weapon_desc* desc, orw_trigger_fn trigger, void* user, std::uint32_t* out) {
    g_seen = *desc, g_trigger = trigger, g_user = user;
    if (g_answer == ORW_OK) *out = 9;
    return g_answer;
}
std::int32_t fake_shoot(std::uint32_t) {
    ++g_shots;
    return ORW_OK;
}

}  // namespace

int main() {
    orw_service_v1 framework{};
    framework.size = sizeof framework;
    framework.register_weapon = fake_register;
    framework.shoot = fake_shoot;

    for (const BalanceMode mode : {BalanceMode::Rac2, BalanceMode::Rac3}) {
        std::uint32_t weapon = 0;
        CHECK(rift::register_weapon(framework, mode, g_game, weapon) == ORW_OK && weapon == 9);
        const orw_weapon_desc& d = g_seen;
        CHECK(d.size == sizeof d);
        CHECK(std::string(d.owner) == "rac3-weapons" && std::string(d.id) == "rac3-weapons/rift-inducer");
        CHECK(std::string(d.name) == "Rift Inducer" && std::string(d.level_name[4]) == "Rift Ripper");
        CHECK(d.level_name[3] == nullptr);
        CHECK(d.look == 30 && d.flags == (ORW_FIRE_CUSTOM | ORW_FLAG_DRY_FIRE));
        const std::int32_t caps[] = {8, 8, 10, 10, 12};
        CHECK(d.level_count == 5 && std::equal(caps, caps + 5, d.level_max_ammo));
        CHECK(d.max_ammo == 8 && d.starting_ammo > 0 && d.starting_ammo <= 8);
        CHECK(d.level_xp[0] > 0 && d.level_xp[0] < d.level_xp[1] && d.level_xp[1] < d.level_xp[2] && d.level_xp[2] < d.level_xp[3]);
        CHECK(d.pickup_ammo > 0);
        CHECK(d.price == 0 && d.ammo_price == 0);  // not sold yet
    }

    // It does not fire yet, and the Lancer underneath marks nothing.
    orw_trigger t{};
    t.size = sizeof t;
    t.weapon = 9, t.held = t.pressed = t.ready = 1, t.ammo = 8, t.level = 1, t.tick_seconds = 1.0f / 60.0f;
    g_trigger(g_user, &t);
    CHECK(g_game.hidden == 1 && g_shots == 0);

    g_answer = ORW_E_INVALID;
    std::uint32_t weapon = 0;
    CHECK(rift::register_weapon(framework, BalanceMode::Rac2, g_game, weapon) == ORW_E_INVALID && weapon == 0);
    return report();
}
