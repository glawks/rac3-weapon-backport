// SPDX-License-Identifier: GPL-3.0-or-later
// What the Nitro Launcher tells the framework in both balance modes, its trigger, its throw, its gun and its files.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <string>

#include "weapons/nitro_launcher/nitro_launcher.hpp"
#include "weapons/nitro_launcher/pictures.hpp"

using rac3::BalanceMode;
using rac3::Candidate;
using rac3::Contact;
using rac3::Vec;
namespace nitro = rac3::nitro_launcher;

namespace {

orw_weapon_desc g_seen{};
std::int32_t g_answer = ORW_OK;
orw_trigger_fn g_trigger = nullptr;
void* g_user = nullptr;
int g_ammo = 0;
nitro::Assets g_assets = nitro::own_assets();

struct FakeGame final : nitro::Game {
    bool in_play = true;
    bool may = true, first_person = false, enemy = false;
    int fires = 0, clicks = 0, marks = 0;
    std::size_t level = 0;
    float gravity = 0.0f;
    bool playing() override { return in_play; }
    void hide_stock_targeting() override {}
    bool may_fire() override { return may; }
    bool aiming() override { return first_person; }
    bool muzzle(Vec, Vec& from) override {
        from = {500, 500, 101};
        return true;
    }
    Vec place() override { return {500, 500, 100}; }
    Vec aim() override { return {1, 0, 0}; }
    Vec side() override { return {0, 1, 0}; }
    bool target(Vec, Vec& place) override {
        place = {500, 506, 100};
        return enemy;
    }
    void show_landing(Vec, Vec, float g) override { ++marks, gravity = g; }
    void fired(std::size_t l) override { ++fires, level = l; }
    void click(bool) override { ++clicks; }
    void start_firing_pose() override {}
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

// `ticks` ticks, with the button down if `held`. How many charges that made.
int shots_in(int ticks, float rate, std::uint32_t level, bool held) {
    const int before = g_game.fires;
    for (int i = 0; i < ticks; ++i) {
        orw_trigger t{};
        t.size = sizeof t;
        t.weapon = 9, t.held = held, t.pressed = held && i == 0, t.ammo = g_ammo, t.level = level;
        t.tick_seconds = 1.0f / rate;
        g_trigger(g_user, &t);
    }
    return g_game.fires - before;
}

void check_trigger(const orw_service_v1& framework, float rate) {
    nitro::Charges charges;
    std::uint32_t weapon = 0;
    CHECK(nitro::register_weapon(framework, BalanceMode::Rac2, g_assets, g_game, charges, weapon) == ORW_OK);
    const int second = static_cast<int>(rate);
    const auto velocity = [&] { return charges.charges().back().velocity; };
    g_game = FakeGame{};
    g_ammo = 100;
    g_game.in_play = false;  // in a menu, or before the level is entered
    CHECK(shots_in(second, rate, 1, true) == 0 && g_game.clicks == 0 && g_game.marks == 0);
    g_game.in_play = true;
    CHECK(shots_in(second * 10, rate, 1, true) == 5 && g_ammo == 95);  // one every two seconds
    CHECK(velocity().x > 0.1f && std::fabs(velocity().y) < 1e-5f && velocity().z > 0.0f && g_game.level == 0);
    CHECK(g_game.marks == second * 10 && std::fabs(g_game.gravity - 13.0f / 3600.0f) < 1e-7f);
    shots_in(second * 2, rate, 1, false);

    g_game.enemy = true;  // it goes for what is ahead by itself
    CHECK(shots_in(1, rate, 4, true) == 1 && velocity().y > 0.1f && std::fabs(velocity().x) < 1e-5f && g_game.level == 3);
    const float usual = velocity().z;
    shots_in(second * 2, rate, 1, false);
    CHECK(shots_in(1, rate, 5, true) == 1 && g_game.level == 4 && velocity().z != 0.0f && std::fabs(usual) < 1.0f);
    shots_in(second * 2, rate, 1, false);

    // In first person not at once, and the way he looks.
    g_game.first_person = true;
    const int wait = static_cast<int>(rate * 2.0f / 3.0f);
    CHECK(shots_in(wait - 1, rate, 1, true) == 0 && shots_in(3, rate, 1, true) == 1 && velocity().x > 0.1f);
    g_game.first_person = g_game.enemy = false;
    shots_in(second * 2, rate, 1, false);

    g_game.may = false;
    CHECK(shots_in(second, rate, 1, true) == 0 && g_game.clicks == 0);
    g_game.may = true;
    g_ammo = 1;
    CHECK(shots_in(second * 5, rate, 1, true) == 1 && g_game.clicks == 1);  // once by itself
    CHECK(shots_in(second, rate, 1, true) == 0 && g_game.clicks == 2);      // and at each press
    g_game.marks = 0;
    shots_in(3, rate, 1, false);
    CHECK(g_game.marks == 0);
}

void check_throw() {
    // Under the gravity it is worked out for it comes down where it should.
    for (const Vec to : {Vec{510, 500, 100}, Vec{500, 494, 103}, Vec{502, 501, 97}}) {
        const Vec from = {500, 500, 101};
        const Vec v = nitro::lob(from, to);
        const float steps = rac3::length({to.x - from.x, to.y - from.y, 0.0f}) / std::hypot(v.x, v.y);
        CHECK(std::fabs(from.z + v.z * steps - 16.0f / 3600.0f * steps * steps * 0.5f - to.z) < 0.02f);
    }
    const Vec up = nitro::lob({500, 500, 100}, {500, 500, 104});
    CHECK(std::isfinite(up.x) && std::isfinite(up.z));

    Vec at, normal;
    const auto floor = [](Vec from, Vec to, Contact& c) {
        if (from.z < 100.0f || to.z >= 100.0f) return false;
        c.point = {to.x, to.y, 100.0f}, c.moby = -1, c.normal = {0, 0, 5};
        return true;
    };
    CHECK(nitro::find_landing({500, 500, 101}, nitro::lob({500, 500, 101}, {510, 500, 100}), 16.0f / 3600.0f, {500, 500, 103}, floor, at, normal));
    CHECK(std::fabs(at.x - 510.0f) < 2.5f && at.z > 100.0f && normal.z == 1.0f);
    CHECK(!nitro::find_landing({500, 500, 101}, {0.1f, 0, 0}, 0.003f, {}, [](Vec, Vec, Contact&) { return false; }, at, normal));

    const auto enemy = [](int slot, Vec aim) { return Candidate{{slot, 1}, aim, 0.5f, false}; };
    const Vec from = {500, 500, 100}, east = {1, 0, 0};
    const auto all = [](const Candidate&) { return true; };
    const std::vector<Candidate> found = {enemy(1, {504, 501.4f, 100}), enemy(2, {508, 500, 100}), enemy(3, {512, 500, 100}), enemy(4, {500, 504, 100})};
    CHECK(nitro::pick_target(from, east, found, all)->target.slot == 2);  // straight ahead rather than near
    CHECK(nitro::pick_target(from, east, found, [](const Candidate& c) { return c.target.slot != 2; })->target.slot == 1);
    CHECK(nitro::pick_target(from, {-1, 0, 0}, found, all) == nullptr);
    CHECK(nitro::pick_target(from, east, {Candidate{{5, 1}, {504, 500, 100}, 0.5f, true}}, all) == nullptr);
}

}  // namespace

int main() {
    nitro::Charges charges;
    orw_service_v1 framework{};
    framework.size = sizeof framework;
    framework.register_weapon = fake_register;
    framework.shoot = fake_shoot;

    for (const BalanceMode mode : {BalanceMode::Rac2, BalanceMode::Rac3}) {
        std::uint32_t weapon = 0;
        CHECK(nitro::register_weapon(framework, mode, g_assets, g_game, charges, weapon) == ORW_OK && weapon == 9);
        const orw_weapon_desc& d = g_seen;
        CHECK(d.size == sizeof d && std::string(d.id) == "rac3-weapons/nitro_launcher" && std::string(d.page_group) == "RaC3");
        CHECK(std::string(d.name) == "Nitro Launcher" && std::string(d.level_name[4]) == "Nitro Eruptor" && d.level_name[3] == nullptr);
        CHECK(d.look == 30 && d.flags == (ORW_FIRE_CUSTOM | ORW_FLAG_DRY_FIRE));
        CHECK(d.level_count == 5 && d.max_ammo == 8 && d.level_max_ammo[2] == 10 && d.level_max_ammo[4] == 12 && d.starting_ammo == 8 &&
              d.pickup_ammo == 1);
        CHECK(d.level_xp[0] == 200 * 32 && d.level_xp[3] == 2600 * 32);
        const bool rac3_mode = mode == BalanceMode::Rac3;
        CHECK(d.price == (rac3_mode ? 1 : 7500) && d.ammo_price == 50 && d.vendor_planet == 0);
        const float damage[2][5] = {{3, 4, 5, 7, 13}, {10, 12, 15, 20, 40}};
        CHECK(std::equal(damage[rac3_mode], damage[rac3_mode] + 5, nitro::balance(mode).damage.begin()));
        CHECK(std::string(d.description).size() < 240 && d.menu_model_source == nullptr && d.level_model_source[0] == nullptr);
        for (const char* file : {d.icon_picture, d.level_menu_picture[4]}) CHECK(std::filesystem::exists(file));
        for (const nitro::Clip& c : g_assets.noises) CHECK(std::filesystem::exists(c.file) && c.range > 0.0f);
        CHECK(std::filesystem::exists(g_assets.charge.mesh) && g_assets.charge.scale > 0.0f);
    }
    for (const float rate : {50.0f, 60.0f}) check_trigger(framework, rate);
    check_throw();
    const auto own = nitro::own_pictures();
    CHECK(own.size() == nitro::kArts);
    for (const auto& p : own) CHECK(p.valid());

    nitro::Assets assets = nitro::own_assets();
    assets.guns[0].model = "v1", assets.guns[0].whole = "whole", assets.guns[0].scale = 0.5f, assets.guns[4].model = "v5";
    const orw_weapon_desc d = nitro::describe(BalanceMode::Rac2, assets);
    CHECK(std::string(d.level_model_source[4]) == "v5" && d.level_model_scale[0] == 0.5f && std::string(d.menu_model_source) == "whole");

    nitro::Gun gun;
    gun.unfold = 0.25f, gun.kick = 0.3f, gun.rest = 0.3f;
    nitro::GunMotion motion;
    CHECK(motion.tick(gun, 0.1f, 0.1f).clip == 0 && motion.tick(gun, 0.1f, 0.3f).clip == 1);
    motion.fired();
    CHECK(motion.tick(gun, 0.1f, 1.0f).clip == 2 && motion.tick(gun, 0.1f, 1.0f).seconds == 0.1f);
    motion.tick(gun, 0.1f, 1.0f);
    CHECK(motion.tick(gun, 0.11f, 1.0f).clip == 1);

    // Without RAC3's files everything is the mod's own.
    int parts = 0;
    const std::filesystem::path nowhere = std::filesystem::temp_directory_path() / "rac3-weapons-no-such-folder";
    const nitro::Assets bare = nitro::rac3_assets(nowhere, nowhere, [&](const std::string&) { ++parts; });
    CHECK(parts >= 6 && bare.charge.mesh == g_assets.charge.mesh && bare.guns[0].model.empty() && bare.icon == g_assets.icon);
    CHECK(bare.menu_pictures == g_assets.menu_pictures && bare.noises[0].file == g_assets.noises[0].file);

    g_answer = ORW_E_INVALID;
    std::uint32_t weapon = 0;
    CHECK(nitro::register_weapon(framework, BalanceMode::Rac2, g_assets, g_game, charges, weapon) == ORW_E_INVALID && weapon == 0);
    return report();
}
