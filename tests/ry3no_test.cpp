// SPDX-License-Identifier: GPL-3.0-or-later
// What the RY3NO tells the framework, in both balance modes.
#include "check.hpp"

#include <string>

#include "weapons/ry3no/ry3no.hpp"

using rac3::BalanceMode;
namespace ry3no = rac3::ry3no;

namespace {

orw_weapon_desc g_seen{};
std::int32_t g_answer = ORW_OK;

std::int32_t fake_register(const orw_weapon_desc* desc, orw_trigger_fn, void*, std::uint32_t* out) {
    g_seen = *desc;
    if (g_answer == ORW_OK) *out = 7;
    return g_answer;
}

}  // namespace

int main() {
    const orw_weapon_desc rac3 = ry3no::describe(BalanceMode::Rac3);
    const orw_weapon_desc rac2 = ry3no::describe(BalanceMode::Rac2);

    // RAC3 mode holds the Stage 0 values. Experience is in the games' 1/32 points.
    const std::int32_t ammo[] = {25, 30, 35, 40, 50};
    const std::uint32_t xp[] = {20000 * 32, 50000 * 32, 90000 * 32, 140000 * 32};
    for (int i = 0; i < 5; ++i) CHECK(rac3.level_max_ammo[i] == ammo[i]);
    for (int i = 0; i < 4; ++i) CHECK(rac3.level_xp[i] == xp[i]);
    CHECK(rac3.starting_ammo == 25);
    CHECK(rac3.cooldown_seconds == 1.0f);

    for (const orw_weapon_desc& d : {rac2, rac3}) {
        CHECK(d.size == sizeof(orw_weapon_desc));
        CHECK(std::string(d.id) == "rac3-weapons/ry3no");  // in players' saves
        CHECK(d.level_count == 5);
        CHECK((d.flags & ORW_FIRE_CUSTOM) != 0);
        CHECK((d.flags & ORW_FLAG_STARTS_OWNED) == 0);
        CHECK(d.pickup_ammo > 0);  // 0 would mean an eighth of the cap
        CHECK(d.price == 0 && d.ammo_price == 0);
    }

    orw_service_v1 framework{};
    framework.size = sizeof framework;
    framework.register_weapon = fake_register;
    std::uint32_t weapon = 0;
    CHECK(ry3no::register_weapon(framework, BalanceMode::Rac3, weapon) == ORW_OK);
    CHECK(weapon == 7);
    CHECK(g_seen.level_xp[0] == xp[0]);
    g_answer = ORW_E_CLOSED;
    CHECK(ry3no::register_weapon(framework, BalanceMode::Rac2, weapon) == ORW_E_CLOSED);
    return report();
}
