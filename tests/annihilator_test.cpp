// SPDX-License-Identifier: GPL-3.0-or-later
// What the Annihilator tells the framework in both balance modes, its trigger, its gun and its files.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <string>

#include "shared/glow_quads.hpp"
#include "weapons/annihilator/annihilator.hpp"
#include "weapons/annihilator/pictures.hpp"

using rac3::BalanceMode;
using rac3::Vec;
namespace ann = rac3::annihilator;

namespace {

orw_weapon_desc g_seen{};
std::int32_t g_answer = ORW_OK;
orw_trigger_fn g_trigger = nullptr;
void* g_user = nullptr;
int g_ammo = 0;
ann::Assets g_assets = ann::own_assets();

struct FakeGame final : ann::Game {
    bool in_play = true;
    bool may = true, first_person = false, turning = false, back = false;
    rac3::Target best;       // what is in the cone
    bool alive = true;
    bool crate = false;
    int fires = 0, clicks = 0, marks = 0;
    std::size_t level = 0;
    float cone = 0.0f;
    bool playing() override { return in_play; }
    void hide_stock_targeting() override {}
    bool may_fire() override { return may; }
    bool aiming() override { return first_person; }
    bool gun_turns() override { return turning; }
    bool recoiling() override { return back; }
    bool target(const rac3::Cone& c, rac3::Candidate& found) override {
        cone = c.near;
        found.target = best;
        return static_cast<bool>(best);
    }
    bool holds(rac3::Target, Vec& aim) override {
        aim = {500, 510, 100};
        return alive;
    }
    void mark(const rac3::Candidate&) override { ++marks; }
    bool breakable_at_muzzle(rac3::Candidate& found) override {
        found.aim = {500, 490, 100};
        return crate;
    }
    bool muzzle(Vec, Vec& from, Vec& direction) override {
        from = {500, 500, 100}, direction = {0, 0, 1};
        return true;
    }
    Vec forward() override { return {1, 0, 0}; }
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

// `ticks` ticks, with the button down if `held`. How many rockets that made.
int rockets_in(int ticks, float rate, std::uint32_t level, bool held) {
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
    ann::Shots shots(60.0f / rate);
    std::uint32_t weapon = 0;
    CHECK(ann::register_weapon(framework, BalanceMode::Rac2, g_assets, g_game, shots, weapon) == ORW_OK);
    const int second = static_cast<int>(rate);
    const auto way = [&] { return shots.rockets().back().way; };
    g_game = FakeGame{};
    g_ammo = 100;
    g_game.in_play = false;  // in a menu, or before the level is entered
    CHECK(rockets_in(second, rate, 1, true) == 0 && g_game.clicks == 0 && g_game.marks == 0);
    g_game.in_play = true;
    CHECK(rockets_in(second * 10, rate, 1, true) == 17 && g_ammo == 83);  // 0.6 seconds apart
    CHECK(way().x == 1.0f && shots.rockets().back().level == 0 && g_game.marks == 0);
    rockets_in(second, rate, 1, false);

    // It locks on after the same target has been the best for five ticks, and loses it after five of another.
    g_game.best = {3, 1};
    rockets_in(6, rate, 1, false);
    CHECK(g_game.marks == 0);
    rockets_in(1, rate, 1, false);
    CHECK(g_game.marks == 1);
    CHECK(rockets_in(1, rate, 5, true) == 1 && way().y == 1.0f && g_game.level == 4);
    g_game.best = {};
    g_game.marks = 0;
    rockets_in(4, rate, 1, false);
    g_game.best = {3, 1};
    rockets_in(1, rate, 1, false);
    CHECK(g_game.marks == 1);
    g_game.alive = false;  // dead: at once
    rockets_in(2, rate, 1, false);
    CHECK(g_game.marks == 1);
    g_game.best = {};
    rockets_in(second, rate, 1, false);

    g_game.crate = true;
    CHECK(rockets_in(1, rate, 1, true) == 1 && way().y == -1.0f);
    rockets_in(second, rate, 1, false);
    g_game.turning = true;  // the way the barrel points, whatever is there
    CHECK(rockets_in(1, rate, 1, true) == 1 && way().z == 1.0f);
    rockets_in(second, rate, 1, false);
    g_game.turning = false;

    // In first person not at once, and the way he looks.
    g_game.first_person = true;
    const int wait = static_cast<int>(rate * 2.0f / 3.0f);
    CHECK(rockets_in(wait - 1, rate, 1, true) == 0 && rockets_in(3, rate, 1, true) == 1 && way().z == 1.0f && g_game.cone < 0.07f);
    g_game.first_person = false;
    rockets_in(second, rate, 1, false);

    g_game.may = false;
    CHECK(rockets_in(second, rate, 1, true) == 0);
    g_game.may = true, g_game.back = true;
    CHECK(rockets_in(second, rate, 1, true) == 0 && g_game.clicks == 0);
    g_game.back = false;
    g_ammo = 1;
    CHECK(rockets_in(second * 2, rate, 1, true) == 1 && g_game.clicks == 1);  // once by itself
    CHECK(rockets_in(second, rate, 1, true) == 0 && g_game.clicks == 2);      // and at each press
}

void check_glows() {
    rac3::Quads quads;
    rac3::Random random(3);
    const Vec eye = {0, 0, 10};
    rac3::random_roll_glow(quads, 0, {}, 0x103080, eye, random);
    CHECK(quads.size() == 3 && (quads[0].corners[0].colour & 0xFFFFFF) == 0x080840 && (quads[1].corners[0].colour & 0xFFFFFF) == 0x103080);
    quads.clear();
    rac3::arc_glow(quads, 1, {}, {Vec{}, Vec{-1, 0, 0}, Vec{-2, 0, 0}, Vec{-3, 0, 0}}, 0x103080, eye, random);
    CHECK(quads.size() == 8);
    for (const rac3::Quad& q : quads) {
        for (const auto& c : q.corners) CHECK(std::isfinite(c.at.x) && std::fabs(c.at.y) <= 0.68f && std::fabs(c.at.z) < 1e-4f && q.picture == 1);
    }
    CHECK(quads[7].corners[2].colour >> 24 == 0 && quads[7].corners[2].at.x == -3.0f);
    const auto own = ann::own_pictures();
    CHECK(own.size() == ann::kArtNumbers.size());
    for (const auto& p : own) CHECK(p.valid());
}

}  // namespace

int main() {
    ann::Shots shots(1.0f);
    orw_service_v1 framework{};
    framework.size = sizeof framework;
    framework.register_weapon = fake_register;
    framework.shoot = fake_shoot;

    for (const BalanceMode mode : {BalanceMode::Rac2, BalanceMode::Rac3}) {
        std::uint32_t weapon = 0;
        CHECK(ann::register_weapon(framework, mode, g_assets, g_game, shots, weapon) == ORW_OK && weapon == 9);
        const orw_weapon_desc& d = g_seen;
        CHECK(d.size == sizeof d && std::string(d.id) == "rac3-weapons/annihilator" && std::string(d.page_group) == "RaC3");
        CHECK(std::string(d.name) == "Annihilator" && std::string(d.level_name[4]) == "Decimator" && d.level_name[3] == nullptr);
        CHECK(d.look == 30 && d.flags == (ORW_FIRE_CUSTOM | ORW_FLAG_DRY_FIRE));
        CHECK(d.level_count == 5 && d.max_ammo == 20 && d.level_max_ammo[4] == 25 && d.starting_ammo == 20 && d.pickup_ammo == 2);
        CHECK(d.level_xp[0] == 800 * 32 && d.level_xp[3] == 12400 * 32);
        const bool rac3_mode = mode == BalanceMode::Rac3;
        CHECK(d.price == (rac3_mode ? 150000 : 100000) && d.ammo_price == 20 && d.vendor_planet == 9);
        const float damage[2][5] = {{8, 10, 13, 18, 23}, {25, 30, 40, 55, 70}};
        CHECK(std::equal(damage[rac3_mode], damage[rac3_mode] + 5, ann::balance(mode).damage.begin()));
        CHECK(std::string(d.description).size() < 240 && d.menu_model_source == nullptr && d.level_model_source[0] == nullptr);
        for (const char* file : {d.icon_picture, d.level_menu_picture[4]}) CHECK(std::filesystem::exists(file));
        for (const ann::Clip& c : g_assets.noises) CHECK(std::filesystem::exists(c.file) && c.range > 0.0f);
        for (const ann::Shape* s : {&g_assets.rocket, &g_assets.last_rocket, &g_assets.mine, &g_assets.heavy_mine, &g_assets.seeker}) {
            CHECK(std::filesystem::exists(s->mesh) && s->scale > 0.0f);
        }
    }
    for (const float rate : {50.0f, 60.0f}) check_trigger(framework, rate);
    check_glows();

    ann::Assets assets = ann::own_assets();
    assets.guns[0].model = "v1", assets.guns[0].whole = "whole", assets.guns[0].scale = 0.5f, assets.guns[4].model = "v5";
    const orw_weapon_desc d = ann::describe(BalanceMode::Rac2, assets);
    CHECK(std::string(d.level_model_source[4]) == "v5" && d.level_model_scale[0] == 0.5f && std::string(d.menu_model_source) == "whole");

    ann::Gun gun;
    gun.unfold = 0.25f, gun.recoil = 0.5f, gun.recoil_speed = 2.0f;
    ann::GunMotion motion(false);
    CHECK(motion.tick(gun, 0.1f, 0.1f).clip == 0 && motion.tick(gun, 0.1f, 0.3f).clip == 1 && !motion.lit());
    motion.fired();
    CHECK(motion.recoiling() && motion.tick(gun, 0.1f, 1.0f).clip == 2);
    motion.tick(gun, 0.1f, 1.0f);
    CHECK(motion.tick(gun, 0.1f, 1.0f).seconds == 0.4f && !motion.lit());  // twice as fast
    int lit = 0;
    float most = 0.0f;
    for (int i = 0; i < 30; ++i) {
        motion.tick(gun, 0.1f, 1.0f);
        lit += motion.lit();
        if (motion.lit()) most = std::max(most, motion.brightness());
    }
    CHECK(lit == 15 && most == 1.0f && !motion.recoiling());

    // Without RAC3's files everything is the mod's own.
    int parts = 0;
    const std::filesystem::path nowhere = std::filesystem::temp_directory_path() / "rac3-weapons-no-such-folder";
    const ann::Assets bare = ann::rac3_assets(nowhere, nowhere, [&](const std::string&) { ++parts; });
    CHECK(parts == 11 && bare.rocket.mesh == g_assets.rocket.mesh && bare.guns[0].model.empty() && bare.icon == g_assets.icon);
    CHECK(bare.menu_pictures == g_assets.menu_pictures && bare.noises[0].file == g_assets.noises[0].file);

    g_answer = ORW_E_INVALID;
    std::uint32_t weapon = 0;
    CHECK(ann::register_weapon(framework, BalanceMode::Rac2, g_assets, g_game, shots, weapon) == ORW_E_INVALID && weapon == 0);
    return report();
}
