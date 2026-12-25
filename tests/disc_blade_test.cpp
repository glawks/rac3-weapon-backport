// SPDX-License-Identifier: GPL-3.0-or-later
// What the Disc Blade Gun tells the framework in both balance modes, and its trigger.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <string>

#include "weapons/disc_blade/disc_blade.hpp"
#include "weapons/disc_blade/looks.hpp"

using rac3::BalanceMode;
using rac3::Vec;
namespace blade = rac3::disc_blade;

namespace {

orw_weapon_desc g_seen{};
std::int32_t g_answer = ORW_OK;
orw_trigger_fn g_trigger = nullptr;
void* g_user = nullptr;
int g_ammo = 0;
blade::Assets g_assets = blade::own_assets();

struct Counting final : rac3::Particles {
    std::size_t count = 0;
    void add(const rac3::Ember&) override { ++count; }
    void add(const rac3::Fade&) override { ++count; }
    void add(const rac3::Flame&) override { ++count; }
    void add(const rac3::Flare&) override { ++count; }
    void add(const rac3::Streak&) override { ++count; }
    void add(const rac3::Dome&) override { ++count; }
    void add(const rac3::Puff&) override { ++count; }
    void add(const rac3::Glare&) override { ++count; }
    void add(const rac3::Debris&) override { ++count; }
};

struct FakeGame final : blade::Game {
    bool in_play = true;
    bool may = true, first_person = false, marked = false, sighted = false;
    int fires = 0, clicks = 0, posed = 0;
    float range = 0.0f;
    bool last = false;
    Vec muzzle;
    bool playing() override { return in_play; }
    void hide_stock_targeting() override {}
    bool may_fire() override { return may; }
    bool aiming() override { return first_person; }
    bool target(const rac3::Cone& cone, rac3::Candidate& found) override {
        range = cone.range;
        found.target = {3, 1};
        return marked;
    }
    bool target_in_sight(const rac3::Cone&, rac3::Candidate& found) override {
        found.target = {4, 1};
        return sighted;
    }
    bool place(rac3::Target, Vec& at) override {
        at = {500, 510, 100};
        return true;
    }
    bool stance(Vec at, blade::Stance& out) override {
        muzzle = at;
        out = {{500, 500, 100}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
        return true;
    }
    void fired(Vec, bool l) override { ++fires, last = l; }
    void click(bool l) override { ++clicks, last = l; }
    void start_firing_pose() override { ++posed; }
    void hold_firing_pose() override {}
} g_game;

std::int32_t fake_register(const orw_weapon_desc* desc, orw_trigger_fn trigger, void* user, std::uint32_t* out) {
    g_seen = *desc, g_trigger = trigger, g_user = user;
    if (g_answer == ORW_OK) *out = 9;
    return g_answer;
}
std::int32_t fake_shoot(std::uint32_t weapon) {
    CHECK(weapon == 9);
    if (g_ammo <= 0) return ORW_E_NO_AMMO;
    --g_ammo;
    return ORW_OK;
}

// `ticks` ticks, with the button down if `held`. How many shots that made.
int shots_in(int ticks, float rate, std::uint32_t level, bool held, bool pressed_first = true) {
    const int before = g_game.fires;
    for (int i = 0; i < ticks; ++i) {
        orw_trigger t{};
        t.size = sizeof t;
        t.weapon = 9, t.held = held, t.pressed = held && pressed_first && i == 0, t.ammo = g_ammo, t.level = level;
        t.tick_seconds = 1.0f / rate;
        g_trigger(g_user, &t);
    }
    return g_game.fires - before;
}

void check_trigger(const orw_service_v1& framework, float rate) {
    blade::Discs discs(rate == 50.0f ? blade::kPal : blade::kNtsc);
    std::uint32_t weapon = 0;
    CHECK(blade::register_weapon(framework, BalanceMode::Rac2, g_assets, g_game, discs, weapon) == ORW_OK);
    const int second = static_cast<int>(rate);
    const auto thrown = [&] { return discs.all().back(); };
    g_game = FakeGame{};
    g_ammo = 100;
    g_game.in_play = false;  // in a menu, or before the level is entered
    CHECK(shots_in(second, rate, 1, true) == 0 && g_game.clicks == 0 && g_game.range == 0.0f);
    g_game.in_play = true;
    CHECK(shots_in(second * 3, rate, 1, true) == 6 && g_ammo == 94);  // held: one every half second
    CHECK(shots_in(second, rate, 1, false) == 0 && g_game.range == 20.0f);
    // 22.5 degrees up without a target, 60.5 with one, and 0.35 a tick.
    CHECK(std::fabs(thrown().velocity.z - 0.35f * std::sin(0.392699f)) < 1e-4f && thrown().velocity.x > 0.3f && !thrown().target);
    g_game.marked = true;
    CHECK(shots_in(1, rate, 4, true) == 1 && g_game.range == 35.0f && thrown().target.slot == 3);
    CHECK(rac3::length(thrown().velocity) < 0.3501f && thrown().position.x == 500.0f);
    shots_in(second, rate, 5, false);
    // V5: straight at it, twice as fast, from its barrels in turn.
    CHECK(shots_in(1, rate, 5, true) == 1 && g_game.last && std::fabs(thrown().velocity.y - 0.7f) < 1e-4f && thrown().level == 4);
    const float barrel = g_game.muzzle.z;
    shots_in(second, rate, 5, false);
    CHECK(shots_in(1, rate, 5, true) == 1 && g_game.muzzle.z == -barrel);
    shots_in(second, rate, 1, false);
    // In first person it goes where he looks, at what he looks at.
    g_game.first_person = true;
    CHECK(shots_in(1, rate, 1, true) == 1 && thrown().velocity.z == 0.0f && !thrown().target);
    shots_in(second, rate, 1, false);
    g_game.sighted = true;
    CHECK(shots_in(1, rate, 1, true) == 1 && thrown().target.slot == 4);
    shots_in(second, rate, 1, false);

    g_game.may = false;  // on a ledge
    CHECK(shots_in(second, rate, 1, true) == 0 && g_game.clicks == 0);
    g_game.may = true;
    g_ammo = 1;
    CHECK(shots_in(second * 2, rate, 1, true) == 1 && g_game.clicks == 0);
    CHECK(shots_in(second, rate, 1, true) == 0 && g_game.clicks == 1);  // at the press alone
}

}  // namespace

int main() {
    blade::Discs discs(blade::kNtsc);
    orw_service_v1 framework{};
    framework.size = sizeof framework;
    framework.register_weapon = fake_register;
    framework.shoot = fake_shoot;

    for (const BalanceMode mode : {BalanceMode::Rac2, BalanceMode::Rac3}) {
        std::uint32_t weapon = 0;
        CHECK(blade::register_weapon(framework, mode, g_assets, g_game, discs, weapon) == ORW_OK && weapon == 9);
        const orw_weapon_desc& d = g_seen;
        CHECK(d.size == sizeof d && std::string(d.id) == "rac3-weapons/disc-blade-gun" && std::string(d.page_group) == "RaC3");
        CHECK(std::string(d.name) == "Disc Blade Gun" && std::string(d.level_name[4]) == "Multi-Disc Gun" && d.level_name[3] == nullptr);
        CHECK(d.look == 30 && d.flags == (ORW_FIRE_CUSTOM | ORW_FLAG_DRY_FIRE));
        CHECK(d.level_count == 5 && d.max_ammo == 25 && d.level_max_ammo[4] == 25 && d.starting_ammo == 25);
        CHECK(d.level_xp[0] == 700 * 32 && d.level_xp[3] == 12100 * 32);
        const bool rac3_mode = mode == BalanceMode::Rac3;
        CHECK(d.price == (rac3_mode ? 175000 : 115000) && d.ammo_price == 10 && d.vendor_planet == 11);
        const float damage[2][5] = {{8, 10, 12, 13, 15}, {25, 30, 35, 40, 45}};
        CHECK(std::equal(damage[rac3_mode], damage[rac3_mode] + 5, blade::balance(mode).damage.begin()));
        CHECK(std::string(d.description).size() < 240 && d.menu_model_source == nullptr && d.level_model_source[0] == nullptr);
        for (const char* file : {d.icon_picture, d.level_menu_picture[4]}) CHECK(std::filesystem::exists(file));
        for (const blade::Clip& c : g_assets.noises) CHECK(std::filesystem::exists(c.file) && c.range > 0.0f);
        CHECK(std::filesystem::exists(g_assets.disc.file));
    }
    for (const float rate : {50.0f, 60.0f}) check_trigger(framework, rate);

    blade::Assets assets = blade::own_assets();
    assets.guns[0] = {"v1", "", "whole", 0.5f, 0.0f, 0.0f}, assets.guns[4].model = "v5";
    const orw_weapon_desc d = blade::describe(BalanceMode::Rac2, assets);
    CHECK(std::string(d.level_model_source[4]) == "v5" && d.level_model_scale[0] == 0.5f && std::string(d.menu_model_source) == "whole");

    const blade::Gun gun = {"", "", "", 1.0f, 0.25f, 0.5f};
    blade::GunMotion motion;
    CHECK(motion.tick(gun, 0.1f, 0.1f).clip == 0 && motion.tick(gun, 0.1f, 0.3f).clip == 1);
    motion.fired();
    CHECK(motion.tick(gun, 0.1f, 1.0f).clip == 2);
    for (int i = 0; i < 5; ++i) motion.tick(gun, 0.1f, 1.0f);
    CHECK(motion.tick(gun, 0.1f, 1.0f).clip == 1);

    blade::GunGlow glow(false);
    CHECK(glow.tick(22) == 120.0f);
    float low = 255.0f, high = 0.0f;
    for (int i = 0; i < 200; ++i) low = std::min(low, glow.tick(30)), high = std::max(high, glow.tick(30));
    CHECK(low > 46.9f && low < 48.0f && high < 175.1f && high > 174.0f);

    // Without RAC3's files everything is the mod's own.
    int parts = 0;
    const std::filesystem::path nowhere = std::filesystem::temp_directory_path() / "rac3-weapons-no-such-folder";
    const blade::Assets bare = blade::rac3_assets(nowhere, nowhere, [&](const std::string&) { ++parts; });
    CHECK(parts == 9 && bare.disc.file == g_assets.disc.file && bare.guns[0].model.empty() && bare.icon == g_assets.icon);
    CHECK(bare.menu_pictures == g_assets.menu_pictures && bare.noises[0].file == g_assets.noises[0].file);

    // Every level's disc ends in a blast of its own that runs out, V4's the largest by far.
    std::size_t made[5] = {};
    for (std::size_t level = 0; level < 5; ++level) {
        Counting particles;
        blade::Looks looks(particles);
        looks.begin({{0.0f, 0.0f, 2.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}});
        blade::Disc disc;
        disc.level = level;
        disc.position = {10.0f, 0.0f, 1.0f};
        looks.burst(disc, {10.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f});
        for (int i = 0; i < 60; ++i) looks.tick_blasts();
        made[level] = particles.count;
        for (int i = 0; i < 60; ++i) looks.tick_blasts();
        CHECK(particles.count == made[level] && made[level] > 0);
    }
    CHECK(made[0] == made[1] && made[1] == made[2] && made[3] > 4 * made[2] && made[4] < made[2]);

    g_answer = ORW_E_INVALID;
    std::uint32_t weapon = 0;
    CHECK(blade::register_weapon(framework, BalanceMode::Rac2, g_assets, g_game, discs, weapon) == ORW_E_INVALID && weapon == 0);
    return report();
}
