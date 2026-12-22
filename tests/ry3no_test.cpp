// SPDX-License-Identifier: GPL-3.0-or-later
// What the RY3NO tells the framework, in both balance modes.
#include "check.hpp"

#include <cstring>
#include <string>
#include <vector>

#include "shared/hero.hpp"
#include "weapons/ry3no/ry3no.hpp"

using rac3::BalanceMode;
namespace ry3no = rac3::ry3no;

namespace {

orw_weapon_desc g_seen{};
std::int32_t g_answer = ORW_OK;
orw_trigger_fn g_trigger = nullptr;
void* g_user = nullptr;
int g_ammo = 0;
bool g_may_fire = true;

bool may_fire() { return g_may_fire; }

std::int32_t fake_register(const orw_weapon_desc* desc, orw_trigger_fn trigger, void* user,
                           std::uint32_t* out) {
    g_seen = *desc;
    g_trigger = trigger;
    g_user = user;
    if (g_answer == ORW_OK) *out = 7;
    return g_answer;
}

std::int32_t fake_shoot(std::uint32_t weapon) {
    CHECK(weapon == 7);
    if (g_ammo == 0) return ORW_E_NO_AMMO;
    --g_ammo;
    return ORW_OK;
}

// One tick with the weapon in hand. True when a volley was fired.
bool tick(int rate, std::uint32_t level, bool held) {
    orw_trigger t{};
    t.size = sizeof t;
    t.weapon = 7;
    t.held = held;
    t.ammo = g_ammo;
    t.level = level;
    t.tick_seconds = 1.0f / static_cast<float>(rate);
    const int before = g_ammo;
    g_trigger(g_user, &t);
    CHECK(before - g_ammo == 0 || before - g_ammo == 1);
    return g_ammo != before;
}

void check_firing(const orw_service_v1& framework, BalanceMode mode) {
    std::uint32_t weapon = 0;
    const int tenths[] = {10, 13, 13, 13, 13};  // of a second between volleys, V1 to V5
    for (const int rate : {50, 60}) {
        for (std::uint32_t level = 1; level <= 5; ++level) {
            CHECK(ry3no::register_weapon(framework, mode, may_fire, weapon) == ORW_OK);
            const int gap = rate * tenths[level - 1] / 10;
            const int rounds = ry3no::balance(mode).max_ammo[level - 1];
            // Held down until it is empty: one round a volley, evenly spaced, then nothing.
            g_ammo = rounds;
            int fired = 0;
            for (int i = 0; i < gap * (rounds + 2); ++i) {
                const bool volley = tick(rate, level, true);
                CHECK(volley == (i % gap == 0 && fired < rounds));
                fired += volley;
            }
            CHECK(fired == rounds && g_ammo == 0);
            // Ammo picked up with the button still down fires at once.
            g_ammo = 2;
            CHECK(tick(rate, level, true));
            // Letting go and pressing again does not beat the wait, and nothing fires by itself.
            for (int i = 1; i < gap; ++i) CHECK(!tick(rate, level, i % 2 == 0));
            for (int i = 0; i < gap; ++i) CHECK(!tick(rate, level, false));
            CHECK(tick(rate, level, true));
            // Nothing fires while the hero may not, however long, and it fires as soon as he may.
            g_ammo = 1;
            g_may_fire = false;
            for (int i = 0; i < 3 * gap; ++i) CHECK(!tick(rate, level, true));
            g_may_fire = true;
            CHECK(tick(rate, level, true));
        }
    }
}

void check_hero() {
    CHECK(rac3::hero_address("ntsc") == 0x189E20);
    CHECK(rac3::hero_address("ntsc2") == 0x189E20);
    CHECK(rac3::hero_address("pal") == 0x189EA0);
    CHECK(rac3::hero_address("other") == 0);
    std::vector<std::uint8_t> memory(0x3000);
    const auto held = [&memory](std::int32_t ticks) { std::memcpy(&memory[0x100 + 0x1240], &ticks, sizeof ticks); };
    held(22);
    CHECK(!rac3::hero_may_fire(memory.data(), 0x100));
    held(23);
    CHECK(rac3::hero_may_fire(memory.data(), 0x100));
    memory[0x100 + 0x22BC] = 1;  // a ledge
    CHECK(!rac3::hero_may_fire(memory.data(), 0x100));
}

}  // namespace

int main() {
    check_hero();
    const orw_weapon_desc rac3 = ry3no::describe(BalanceMode::Rac3);
    const orw_weapon_desc rac2 = ry3no::describe(BalanceMode::Rac2);

    // RAC3 mode holds the Stage 0 values. Experience is in the games' 1/32 points.
    const std::int32_t ammo[] = {25, 30, 35, 40, 50};
    const std::uint32_t xp[] = {20000 * 32, 50000 * 32, 90000 * 32, 140000 * 32};
    for (int i = 0; i < 5; ++i) CHECK(rac3.level_max_ammo[i] == ammo[i]);
    for (int i = 0; i < 4; ++i) CHECK(rac3.level_xp[i] == xp[i]);
    CHECK(rac3.starting_ammo == 25);

    for (const orw_weapon_desc& d : {rac2, rac3}) {
        CHECK(d.size == sizeof(orw_weapon_desc));
        CHECK(std::string(d.id) == "rac3-weapons/ry3no");  // in players' saves
        CHECK(d.level_count == 5);
        CHECK((d.flags & ORW_FIRE_CUSTOM) != 0);
        CHECK((d.flags & ORW_FLAG_STARTS_OWNED) == 0);
        CHECK(d.cooldown_seconds == 0.0f);  // the weapon keeps its own rate
        CHECK(d.pickup_ammo > 0);  // 0 would mean an eighth of the cap
        CHECK(d.price == 0 && d.ammo_price == 0);
    }

    orw_service_v1 framework{};
    framework.size = sizeof framework;
    framework.register_weapon = fake_register;
    framework.shoot = fake_shoot;
    std::uint32_t weapon = 0;
    CHECK(ry3no::register_weapon(framework, BalanceMode::Rac3, may_fire, weapon) == ORW_OK);
    CHECK(weapon == 7);
    CHECK(g_seen.level_xp[0] == xp[0]);
    check_firing(framework, BalanceMode::Rac2);
    check_firing(framework, BalanceMode::Rac3);
    g_answer = ORW_E_CLOSED;
    CHECK(ry3no::register_weapon(framework, BalanceMode::Rac2, may_fire, weapon) == ORW_E_CLOSED);
    return report();
}
