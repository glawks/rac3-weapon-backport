// SPDX-License-Identifier: GPL-3.0-or-later
// What the RY3NO tells the framework in both balance modes, its firing, and the hero's fields it uses.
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

struct FakeGame final : ry3no::Game {
    bool in_play = true;
    bool can_fire = true, has_gun = true, first_person = false;
    int poses = 0, holds = 0;
    std::vector<std::size_t> fired_at;
    bool playing() override { return in_play; }
    bool may_fire() override { return can_fire; }
    bool aiming() override { return first_person; }
    bool muzzle(rac3::Vec offset, rac3::Vec& from, rac3::Vec& direction) override {
        CHECK(offset.x == 0.513f && offset.y == -1.0f && offset.z == 0.183f);
        from = {100, 200, 50};
        direction = {0, 1, 0};
        return has_gun;
    }
    bool turns = false, obstacle = false;
    std::vector<rac3::Candidate> in_cone;
    std::size_t marked = 0;
    bool gun_turns() override { return turns; }
    rac3::Vec rally(float ahead, float up) override {
        CHECK(ahead == 10.0f && up == 3.0f);
        return {100, 210, 54};
    }
    std::vector<rac3::Candidate> targets(const rac3::Cone& cone, std::size_t most) override {
        CHECK(cone.range == 48.0f && (most == 8 || most == 16));
        return in_cone;
    }
    bool breakable_at_muzzle(rac3::Candidate& found) override {
        found = {{99, 1}, {101, 200, 50}, 1, true};
        return obstacle;
    }
    void mark(const std::vector<rac3::Candidate>& targets) override { marked = targets.size(); }
    void start_firing_pose() override { ++poses; }
    void fired(std::size_t level, rac3::Vec) override { fired_at.push_back(level); }
    void hold_firing_pose() override { ++holds; }
    bool recoils = false;
    int clicks = 0;
    bool recoiling() override { return recoils; }
    void click() override { ++clicks; }
} g_game;
rac3::Missiles g_missiles;
ry3no::Strikes g_strikes;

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
bool tick(int rate, std::uint32_t level, bool held, BalanceMode mode = BalanceMode::Rac3) {
    orw_trigger t{};
    t.size = sizeof t;
    t.weapon = 7;
    t.held = held;
    t.ammo = g_ammo;
    t.level = level;
    t.tick_seconds = 1.0f / static_cast<float>(rate);
    const int before = g_ammo, poses = g_game.poses, holds = g_game.holds;
    g_missiles.clear();
    g_game.fired_at.clear();
    g_trigger(g_user, &t);
    CHECK(before - g_ammo == 0 || before - g_ammo == 1);
    // Missiles and a new pose come with a shot and only then. The pose holds while the button does.
    const std::size_t volley = level == 1 ? 8 : 16;
    CHECK(g_missiles.all().size() == (g_ammo != before ? volley : 0));
    // The V1 missile hits, then splashes for a tenth. From V2 on the splash is all.
    for (const rac3::Missile& m : g_missiles.all()) {
        const float rac2[] = {100, 117, 133, 150, 167};
        const bool original = mode == BalanceMode::Rac3;
        const float full = original ? 250.0f + 50.0f * static_cast<float>(level) : rac2[level - 1];
        CHECK(m.level == level - 1);
        CHECK(m.warhead.weapon == 7 && m.warhead.radius == (level == 5 ? 1.0f : 4.0f));
        CHECK(m.warhead.blast == (level == 1 ? 0.0f : 1.25f));
        CHECK(m.gathers == (level == 5) && (level != 5 || (!m.target && m.rally.z == 54)));
        CHECK(m.warhead.direct == (level == 1 ? full : 0.0f));
        CHECK(m.warhead.splash == (level == 1 ? (original ? 30.0f : 10.0f) : full));
    }
    CHECK(g_game.poses - poses == before - g_ammo);
    CHECK(g_game.fired_at.size() == static_cast<std::size_t>(before - g_ammo));
    CHECK(g_game.fired_at.empty() || g_game.fired_at[0] == level - 1);
    CHECK(g_game.holds - holds == (held && g_game.can_fire ? 1 : 0));
    return g_ammo != before;
}

// Empty, as ryno_update has it.
void check_click(const orw_service_v1& framework) {
    std::uint32_t weapon = 0;
    CHECK(ry3no::register_weapon(framework, BalanceMode::Rac3, {}, g_game, g_missiles, g_strikes, weapon) == ORW_OK);
    const auto press = [](bool held, bool pressed) {
        orw_trigger t{};
        t.size = sizeof t, t.weapon = 7, t.level = 1, t.tick_seconds = 1.0f / 60.0f;
        t.held = held, t.pressed = pressed, t.ammo = g_ammo;
        const int before = g_game.clicks;
        g_trigger(g_user, &t);
        return g_game.clicks - before;
    };
    g_ammo = 1;
    CHECK(press(true, true) == 0 && g_ammo == 0);
    // The button still down: once, as soon as the recoil is over, though the wait is not.
    g_game.recoils = true;
    for (int i = 0; i < 16; ++i) CHECK(press(true, false) == 0);
    g_game.recoils = false;
    CHECK(press(true, false) == 1);
    for (int i = 0; i < 100; ++i) CHECK(press(true, false) == 0);
    CHECK(press(false, false) == 0 && press(true, true) == 1 && press(true, false) == 0);
    // Not while he may not fire, nor in the first two thirds of a second of aiming.
    // Nor in a menu, or before the level is entered.
    g_game.in_play = false;
    CHECK(press(true, true) == 0);
    g_game.in_play = true;
    g_game.can_fire = false;
    CHECK(press(true, true) == 0);
    g_game.can_fire = true, g_game.first_person = true;
    CHECK(press(true, true) == 0);
    g_game.first_person = false;
    // Never with ammo, however fast he presses.
    g_ammo = 5;
    for (int i = 0; i < 50; ++i) CHECK(press(i % 2 == 0, i % 2 == 0) == 0);
    g_ammo = 0;
}

void check_firing(const orw_service_v1& framework, BalanceMode mode) {
    std::uint32_t weapon = 0;
    const int tenths[] = {10, 13, 13, 13, 13};  // of a second between volleys, V1 to V5
    for (const int rate : {50, 60}) {
        for (std::uint32_t level = 1; level <= 5; ++level) {
            CHECK(ry3no::register_weapon(framework, mode, {}, g_game, g_missiles, g_strikes, weapon) == ORW_OK);
            const int gap = rate * tenths[level - 1] / 10;
            const int rounds = ry3no::balance(mode).max_ammo[level - 1];
            // Held down until it is empty: one round a volley, evenly spaced, then nothing.
            g_ammo = rounds;
            int fired = 0;
            for (int i = 0; i < gap * (rounds + 2); ++i) {
                const bool volley = tick(rate, level, true, mode);
                CHECK(volley == (i % gap == 0 && fired < rounds));
                fired += volley;
            }
            CHECK(fired == rounds && g_ammo == 0);
            // Ammo picked up with the button still down fires at once.
            g_ammo = 2;
            CHECK(tick(rate, level, true, mode));
            // Letting go and pressing again does not beat the wait, and nothing fires by itself.
            for (int i = 1; i < gap; ++i) CHECK(!tick(rate, level, i % 2 == 0, mode));
            for (int i = 0; i < gap; ++i) CHECK(!tick(rate, level, false, mode));
            CHECK(tick(rate, level, true, mode));
            // Nothing fires while the hero may not, however long, and it fires as soon as he may.
            g_ammo = 1;
            g_game.can_fire = false;
            for (int i = 0; i < 3 * gap; ++i) CHECK(!tick(rate, level, true, mode));
            g_game.can_fire = true;
            CHECK(tick(rate, level, true, mode));
        }
    }
}

// V5 ignores what is ahead: no marks, no targets, and one strike a volley with its damage.
void check_v5(const orw_service_v1& framework) {
    std::uint32_t weapon = 0;
    CHECK(ry3no::register_weapon(framework, BalanceMode::Rac3, {}, g_game, g_missiles, g_strikes, weapon) == ORW_OK);
    g_strikes.clear();
    g_game.in_cone = {{{5, 1}, {120, 200, 50}, 1, false}};
    g_game.obstacle = true;
    g_ammo = 1;
    CHECK(tick(60, 5, true) && g_game.marked == 0);
    for (const rac3::Missile& m : g_missiles.all()) CHECK(m.course.y == 1);
    int strikes = 0;
    for (int i = 0; i < 200; ++i) {
        g_strikes.tick(1.0f / 60.0f, {}, [&](const ry3no::Strike& s) {
            ++strikes;
            CHECK(s.weapon == 7 && s.damage == 500 && s.place.y == 210);
        });
    }
    CHECK(strikes == 1 && g_strikes.empty());
    g_game.in_cone.clear();
    g_game.obstacle = false;
}

// In first person the first shot waits: 40 ticks at 60 a second, 33 at 50, as in both games.
void check_aim_delay(const orw_service_v1& framework) {
    std::uint32_t weapon = 0;
    for (const int rate : {50, 60}) {
        const int delay = rate == 60 ? 40 : 33;
        CHECK(ry3no::register_weapon(framework, BalanceMode::Rac3, {}, g_game, g_missiles, g_strikes, weapon) == ORW_OK);
        g_ammo = 10;
        CHECK(tick(rate, 1, true));
        for (int i = 0; i < rate; ++i) tick(rate, 1, false);
        // Twice, since leaving first person starts it over.
        for (int round = 0; round < 2; ++round) {
            g_game.first_person = true;
            for (int i = 1; i < delay; ++i) CHECK(!tick(rate, 1, true));
            CHECK(tick(rate, 1, true));
            // From then on only the usual wait counts.
            for (int i = 1; i < rate; ++i) CHECK(!tick(rate, 1, true));
            CHECK(tick(rate, 1, true));
            for (int i = 0; i < rate; ++i) tick(rate, 1, false);
            g_game.first_person = false;
            tick(rate, 1, false);
        }
        CHECK(tick(rate, 1, true));  // none outside it
    }
}

// How a V1 volley is shared out.
void check_sharing(const orw_service_v1& framework) {
    std::uint32_t weapon = 0;
    const auto volley = [&] {
        CHECK(ry3no::register_weapon(framework, BalanceMode::Rac3, {}, g_game, g_missiles, g_strikes, weapon) == ORW_OK);
        g_ammo = 1;
        CHECK(tick(60, 1, true));
        std::vector<int> slots;
        for (const rac3::Missile& m : g_missiles.all()) slots.push_back(m.target.slot);
        return slots;
    };
    using Slots = std::vector<int>;
    CHECK(volley() == Slots(8, -1));
    for (const rac3::Missile& m : g_missiles.all()) CHECK(m.course.y == 1);
    g_game.in_cone = {{{5, 1}, {120, 200, 50}, 1, false}};
    CHECK(volley() == Slots(8, 5) && g_game.marked == 1);
    for (const rac3::Missile& m : g_missiles.all()) CHECK(m.course.x == 1);
    // Three: one each, the rest to the best.
    g_game.in_cone.push_back({{6, 1}, {100, 220, 50}, 1, false});
    g_game.in_cone.push_back({{7, 1}, {100, 220, 60}, 1, false});
    CHECK((volley() == Slots{5, 6, 7, 5, 5, 5, 5, 5}));
    g_game.obstacle = true;
    CHECK((volley() == Slots{99, 5, 6, 7, 5, 5, 5, 5}));
    g_game.turns = true;  // along the barrel, targets or not
    volley();
    for (const rac3::Missile& m : g_missiles.all()) CHECK(m.course.y == 1 && m.target);
    g_game.in_cone.clear();
    CHECK((volley() == Slots{99, -1, -1, -1, -1, -1, -1, -1}));
    g_game.turns = g_game.obstacle = false;
}

void check_hero() {
    CHECK(rac3::hero_address("ntsc") == 0x189E20);
    CHECK(rac3::hero_address("ntsc2") == 0x189E20);
    CHECK(rac3::hero_address("pal") == 0x189EA0);
    CHECK(rac3::hero_address("other") == 0);
    std::vector<std::uint8_t> memory(0x6000);
    constexpr std::uint32_t kHero = 0x100, kGun = 0x4000;
    const auto put = [&memory](std::uint32_t at, auto value) { std::memcpy(&memory[at], &value, sizeof value); };
    const auto put_vec = [&put](std::uint32_t at, rac3::Vec v) {
        put(at, v.x);
        put(at + 4, v.y);
        put(at + 8, v.z);
    };
    rac3::Hero hero(memory.data(), kHero);
    put(kHero + 0x1240, 22);
    CHECK(!hero.may_fire());
    put(kHero + 0x1240, 23);
    CHECK(hero.may_fire());
    memory[kHero + 0x22BC] = 1;  // a ledge
    CHECK(!hero.may_fire());

    // The muzzle: no gun, then one whose barrel points along +X, its axes being right, back and up.
    rac3::Vec from, direction;
    CHECK(!hero.muzzle({}, from, direction));
    put(kHero + 0x1220, kGun);
    put_vec(kGun + 0x10, {10, 20, 30});
    put_vec(kGun + 0xC0, {0, -1, 0});
    put_vec(kGun + 0xD0, {-1, 0, 0});
    put_vec(kGun + 0xE0, {0, 0, 1});
    put_vec(kHero + 0x760, {0, 0.6f, 0.8f});
    CHECK(hero.muzzle({0.5f, -1.0f, 0.25f}, from, direction));
    CHECK(from.x == 11 && from.y == 19.5f && from.z == 30.25f);
    CHECK(direction.y == 0.6f && direction.z == 0.8f);
    put(kHero + 0x24EC, std::int16_t{1});
    CHECK(hero.muzzle({}, from, direction) && direction.x == 1 && direction.z == 0);
    CHECK(!hero.in_first_person());
    put(kHero + 0x2294, 0x1D);
    CHECK(hero.in_first_person());

    // The Lancer underneath: its target goes and its search waits. Any other gun is left alone.
    constexpr std::uint32_t kState = 0x4800;
    const auto put_state = [&] {
        put(kState, std::uint32_t{0x1234});
        put(kState + 6, std::int16_t{0});
    };
    put(kGun + 0x68, kState);
    put(kGun + 0xAA, std::uint16_t{0x5D3});
    put_state();
    hero.hold_lancer_targeting();
    CHECK(memory[kState] == 0x34 && memory[kState + 6] == 0);
    put(kGun + 0xAA, std::uint16_t{0x5D2});
    hero.hold_lancer_targeting();
    CHECK(memory[kState] == 0 && memory[kState + 1] == 0 && memory[kState + 6] == 5);
    put(kGun + 0x68, 0xFFFFFFF0u);  // not an address
    hero.hold_lancer_targeting();

    // The pose's age is kept under the Lancer's limit of 10, but only while a pose is up.
    const auto age = [&] {
        std::int32_t v;
        std::memcpy(&v, &memory[kHero + 0x1D8], sizeof v);
        return v;
    };
    put(kHero + 0x1D8, 9);
    hero.hold_firing_pose();
    CHECK(age() == 9);
    memory[kHero + 0x22B8] = 1;
    hero.hold_firing_pose();
    CHECK(age() == 8);
    put(kHero + 0x1D8, 3);
    hero.hold_firing_pose();
    CHECK(age() == 3);

    // His other hand joins the first, but only while that one holds something.
    hero.hold_in_both_hands();
    CHECK(memory[kHero + 0x22BB] == 0);
    memory[kHero + 0x22BB] = 1;
    hero.hold_in_both_hands();
    CHECK(memory[kHero + 0x22BB] == 2);

    // Holding the borrowed Lancer as another item: that one's joint, hands and movements, if he has them.
    constexpr std::uint32_t kOwn = 0x5000, kLike = 0x5100, kHim = 0x5200, kModel = 0x5300;
    const auto get = [&](std::uint32_t at) {
        std::int32_t v;
        std::memcpy(&v, &memory[at], sizeof v);
        return v;
    };
    const std::uint32_t fields[] = {0x10, 0x1C, 0x28, 0x2C, 0x30, 0x34};
    const std::int32_t of_glove[] = {7, 0, 2, 3, -1, 0};
    for (std::size_t i = 0; i < 6; ++i) put(kOwn + fields[i], std::int32_t{1}), put(kLike + fields[i], of_glove[i]);
    put(kOwn + 0x14, 0x5D2), put(kLike + 0x14, 0xC0);
    put(kHero + 0x2290, kHim), put(kHim + 0x24, kModel);
    memory[kModel + 0x0C] = 4;
    CHECK(!hero.hold_like(kOwn, kLike) && get(kOwn + 0x28) == 1 && memory[kHero + 0x22BB] == 2);  // no such movement there
    put(kModel + 0x48 + 8, 0x100), put(kModel + 0x48 + 12, 0x100);
    CHECK(!hero.hold_like(0, kLike) && !hero.hold_like(kOwn, 0));
    put(kGun + 0xAA, std::uint16_t{0xC0});
    CHECK(!hero.hold_like(kOwn, kLike) && get(kOwn + 0x28) == 1);
    put(kGun + 0xAA, std::uint16_t{0x5D2});
    CHECK(hero.hold_like(kOwn, kLike) && memory[kHero + 0x22BB] == 0);
    for (std::size_t i = 0; i < 6; ++i) CHECK(get(kOwn + fields[i]) == of_glove[i] && get(kLike + fields[i]) == of_glove[i]);
    CHECK(get(kOwn + 0x14) == 0x5D2);
    memory[kModel + 0x0C] = 3;
    CHECK(!hero.hold_like(kOwn, kLike));
}

}  // namespace

int main() {
    check_hero();
    const ry3no::Assets assets;
    const orw_weapon_desc rac3 = ry3no::describe(BalanceMode::Rac3, assets);
    const orw_weapon_desc rac2 = ry3no::describe(BalanceMode::Rac2, assets);

    // RAC3 mode holds the Stage 0 values. Experience is in the games' 1/32 points.
    const std::int32_t ammo[] = {25, 30, 35, 40, 50};
    const std::uint32_t xp[] = {20000 * 32, 50000 * 32, 90000 * 32, 140000 * 32};
    for (int i = 0; i < 5; ++i) CHECK(rac3.level_max_ammo[i] == ammo[i]);
    for (int i = 0; i < 4; ++i) CHECK(rac3.level_xp[i] == xp[i]);
    CHECK(rac3.starting_ammo == 25);
    CHECK(rac3.xp_scale == 100.0f && rac2.xp_scale == 10.0f);
    CHECK(rac3.price == 3000000 && rac3.ammo_price == 1000 && rac3.vendor_planet == 20);
    CHECK(rac2.price == 1000000 && rac2.ammo_price == 400 && rac2.vendor_planet == 4);
    // Both modes need the same kills for each level.
    for (int i = 0; i < 4; ++i) CHECK(rac3.level_xp[i] / rac3.xp_scale == rac2.level_xp[i] / rac2.xp_scale);

    for (const orw_weapon_desc& d : {rac2, rac3}) {
        CHECK(d.size == sizeof(orw_weapon_desc));
        CHECK(std::string(d.id) == "rac3-weapons/ry3no");  // in players' saves
        CHECK(d.level_count == 5);
        CHECK((d.flags & ORW_FIRE_CUSTOM) != 0);
        CHECK((d.flags & ORW_FLAG_STARTS_OWNED) == 0);
        CHECK(d.cooldown_seconds == 0.0f);  // the weapon keeps its own rate
        CHECK(d.pickup_ammo > 0);  // 0 would mean an eighth of the cap
        // V1 to V4 go by the weapon's name.
        CHECK(std::string(d.name) == "RY3NO" && std::string(d.level_name[4]) == "RYNOCIRATOR" && d.level_name[3] == nullptr);
        CHECK(!std::string(d.description).empty() && d.icon_picture == nullptr && d.level_menu_picture[0] == nullptr);
    }

    orw_service_v1 framework{};
    framework.size = sizeof framework;
    framework.register_weapon = fake_register;
    framework.shoot = fake_shoot;
    std::uint32_t weapon = 0;
    CHECK(ry3no::register_weapon(framework, BalanceMode::Rac3, {}, g_game, g_missiles, g_strikes, weapon) == ORW_OK);
    CHECK(weapon == 7);
    CHECK(g_seen.level_xp[0] == xp[0]);
    check_sharing(framework);
    check_aim_delay(framework);
    check_v5(framework);
    check_firing(framework, BalanceMode::Rac2);
    check_firing(framework, BalanceMode::Rac3);
    check_click(framework);
    // No gun moby to fire from (it is being swapped): the round is spent, nothing flies.
    CHECK(ry3no::register_weapon(framework, BalanceMode::Rac3, {}, g_game, g_missiles, g_strikes, weapon) == ORW_OK);
    g_game.has_gun = false;
    g_ammo = 1;
    orw_trigger t{};
    t.size = sizeof t;
    t.weapon = 7;
    t.held = 1;
    t.level = 1;
    t.tick_seconds = 1.0f / 60.0f;
    g_missiles.clear();
    g_trigger(g_user, &t);
    CHECK(g_ammo == 0 && g_missiles.all().empty());
    g_answer = ORW_E_CLOSED;
    CHECK(ry3no::register_weapon(framework, BalanceMode::Rac2, {}, g_game, g_missiles, g_strikes, weapon) == ORW_E_CLOSED);
    return report();
}
