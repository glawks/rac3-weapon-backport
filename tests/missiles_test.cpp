// SPDX-License-Identifier: GPL-3.0-or-later
// The missiles' flight and what ends it, at both games' tick rates.
#include "check.hpp"

#include <cmath>

#include "shared/missiles.hpp"

using rac3::Missile;
using rac3::Missiles;
using rac3::Vec;

namespace {

bool near(float a, float b, float slack) { return std::fabs(a - b) <= slack; }

// Nothing to meet, unless a wall (x at least `wall`) or a floor (z at most `floor`) is put there.
struct FakeWorld final : rac3::World {
    float wall = 1e9f, floor = -1e9f;
    int moby = -1;
    bool shot(Vec from, Vec to, rac3::Contact& c) override {
        if (to.x < wall) return false;
        const float t = (wall - from.x) / (to.x - from.x);
        c = {from + (to - from) * t, moby};
        return true;
    }
    bool ground(Vec, Vec to, Vec& point) override {
        if (to.z > floor) return false;
        point = {to.x, to.y, floor};
        return true;
    }
    // The target, while it lives.
    bool alive = false;
    Vec place, aim;
    bool find(rac3::Target target, Vec& p, Vec& a) override {
        CHECK(target.slot == 9 && target.identity == 77);
        p = place, a = aim;
        return alive;
    }
} g_open;
const auto g_met = [](const Missile&, const rac3::Contact&) { CHECK(!"met something"); };

constexpr Vec kHero = {500, 500, 100};

void check_flight(float rate) {
    const float tick = 1.0f / rate;
    const rac3::MissileKind kind = {50, 4, 10, 360, 600, 0, 5, 60};
    Missiles missiles(7);
    const Vec course = rac3::unit({1, 2, 0.5f});
    for (int i = 0; i < 200; ++i) missiles.launch(kind, {}, kHero, course);
    int left_turning = 0;
    for (const Missile& m : missiles.all()) {
        CHECK(!m.waiting());
        const float degrees = 57.29578f * std::acos(rac3::dot(m.forward, m.course));
        CHECK(degrees > 3.9f && degrees < 10.1f);
        const float spin = 57.29578f * std::fabs(m.spin_rate);
        CHECK(spin > 359.9f && spin < 600.1f);
        left_turning += m.spin_rate > 0;
    }
    CHECK(left_turning > 60 && left_turning < 140);  // both ways round

    int gone = 0, ticks = 0;
    while (!missiles.all().empty() && ticks < 1000) {
        missiles.tick(tick, kHero, {}, g_open, g_met, [&gone](const Missile&) { ++gone; });
        ++ticks;
        const float flown = 50.0f * tick * static_cast<float>(ticks);
        for (const Missile& m : missiles.all()) {
            // Unit axes at right angles, right-handed.
            CHECK(near(rac3::length(m.forward), 1, 1e-4f) && near(rac3::length(m.side), 1, 1e-4f));
            CHECK(near(rac3::dot(m.forward, m.side), 0, 1e-4f));
            CHECK(near(rac3::dot(rac3::cross(m.forward, m.side), m.up), 1, 1e-3f));
            // The corkscrew stays around the course: its radius is at most speed * sin 10 / spin.
            const Vec away = m.position - kHero;
            const float along = rac3::dot(away, m.course);
            CHECK(along > flown * 0.98f && along < flown * 1.0001f + 0.01f);
            CHECK(rac3::length(away - m.course * along) < 3.0f);
        }
    }
    CHECK(gone == 200);
    CHECK(near(static_cast<float>(ticks) * tick, 1.2f, 0.05f));  // 60 units at 50 a second
}

void check_life(float rate) {
    // Slow enough to die of age: 5 seconds, to the tick.
    Missiles missiles;
    missiles.launch({1, 4, 10, 360, 600, 0, 5, 60}, {}, kHero, {1, 0, 0});
    int ticks = 0;
    while (!missiles.all().empty() && ticks < 1000) {
        missiles.tick(1.0f / rate, kHero, {}, g_open, g_met, [](const Missile&) {});
        ++ticks;
    }
    CHECK(ticks == static_cast<int>(rate * 5));
}

void check_delay() {
    Missiles missiles(3);
    for (int i = 0; i < 16; ++i) missiles.launch({40, 4, 10, 360, 600, 0.5f, 5, 60}, {}, kHero, {1, 0, 0});
    int started_at[2] = {1000, 0};
    for (int i = 0; i < 40; ++i) {
        // The gun moves, and a missile leaves from where it is by then.
        const Vec gun = {500, 500 + 0.1f * static_cast<float>(i), 100};
        int waiting = 0;
        for (const Missile& m : missiles.all()) waiting += m.waiting();
        missiles.tick(1.0f / 60.0f, kHero, gun, g_open, g_met, [](const Missile&) {});
        int still = 0;
        for (const Missile& m : missiles.all()) {
            still += m.waiting();
            if (m.waiting()) CHECK(m.position.y == gun.y);
        }
        if (still < waiting) {
            if (i < started_at[0]) started_at[0] = i;
            started_at[1] = i;
        }
    }
    CHECK(missiles.all().size() == 16);
    CHECK(started_at[0] < 10 && started_at[1] > 15 && started_at[1] <= 30);
}

void check_edges() {
    // Straight up has no side of its own to lean to: still finite.
    Missiles missiles;
    missiles.launch({50, 4, 10, 360, 600, 0, 5, 60}, {}, kHero, {0, 0, 1});
    missiles.launch({50, 4, 10, 360, 600, 0, 5, 60}, {}, kHero, {0, 0, 0});
    missiles.tick(0.02f, kHero, {}, g_open, g_met, [](const Missile&) {});
    CHECK(missiles.all().size() == 2);
    for (const Missile& m : missiles.all()) CHECK(near(rac3::length(m.position - kHero), 1, 1e-3f));
    // Out of the level's space.
    missiles.clear();
    missiles.launch({50, 0, 0, 0, 0, 0, 5, 60}, {}, {500, 500, 2.5f}, {0, 0, -1});
    missiles.tick(0.02f, {500, 500, 2.5f}, {}, g_open, g_met, [](const Missile&) {});
    CHECK(missiles.all().empty());
}

void check_wall(float rate) {
    FakeWorld world;
    world.wall = 510.0f;
    world.moby = 42;
    Missiles missiles;
    const rac3::Warhead warhead = {7, 300, 30, 4};
    for (int i = 0; i < 8; ++i) missiles.launch({50, 4, 10, 360, 600, 0, 5, 60}, warhead, kHero, {1, 0, 0});
    int met = 0, gone = 0, ticks = 0;
    while (!missiles.all().empty() && ++ticks < 1000) {
        missiles.tick(1.0f / rate, kHero, {}, world,
                      [&](const Missile& m, const rac3::Contact& c) {
                          ++met;
                          CHECK(near(m.position.x, 510, 1e-3f) && c.moby == 42 && m.warhead.weapon == 7);
                          CHECK(m.warhead.direct == 300 && m.warhead.splash == 30);
                      },
                      [&](const Missile&) { ++gone; });
    }
    CHECK(met == 8 && gone == 8);  // each once
    CHECK(near(static_cast<float>(ticks) / rate, 0.2f, 0.03f));
}

void check_ground() {
    // Fired down at a floor at a flat angle: it keeps 0.3 above it and flies on.
    FakeWorld world;
    world.floor = 99.0f;
    Missiles missiles;
    missiles.launch({50, 0, 0, 0, 0, 0, 5, 60}, {}, kHero, {1, 0, -0.2f});
    for (int i = 0; i < 40; ++i) {
        missiles.tick(1.0f / 60.0f, kHero, {}, world, g_met, [](const Missile&) {});
        for (const Missile& m : missiles.all()) CHECK(m.position.z > 99.299f);
    }
    CHECK(missiles.all().size() == 1 && near(missiles.all()[0].position.z, 99.3f, 1e-3f));
}

void check_pull() {
    for (const bool dies : {false, true}) {
        FakeWorld world;
        world.alive = true;
        world.place = {530, 500, 100};
        world.aim = {530, 500, 101};
        Missiles missiles(5);
        for (int i = 0; i < 8; ++i) missiles.launch({50, 4, 10, 360, 600, 0, 5, 60}, {}, kHero, {1, 0, 0}, {9, 77});
        float closest = 100;
        for (int tick = 1; tick <= 48; ++tick) {
            if (dies && tick == 10) world.alive = false;
            missiles.tick(1.0f / 60.0f, kHero, {}, world, g_met, [](const Missile&) {});
            for (const Missile& m : missiles.all()) {
                CHECK(static_cast<bool>(m.target) == (!dies || tick < 10));
                // The course never turns: only the last 5 units pull it in.
                CHECK(m.course.x == 1);
                const float along = rac3::dot(m.position - kHero, m.course);
                if (tick < 28) CHECK(near(along, 50.0f / 60 * static_cast<float>(tick), 0.4f));
                if (tick == 42) closest = std::fmin(closest, rac3::length(m.position - world.aim));
            }
        }
        // By then it would be 5 units past, and is held at the target instead.
        CHECK(dies ? closest > 3.5f : closest < 2.0f);
    }
}

// The RYNOCIRATOR's: wide spirals that are pulled to the rally point and stay about it.
void check_rally(float rate) {
    const Vec rally = {510, 500, 104};
    Missiles missiles(9);
    for (int i = 0; i < 16; ++i) {
        Missile& m = missiles.launch({40, 50, 70, 360, 600, 0.5f, 2, 60}, {}, kHero, {1, 0, 0});
        m.gathers = true;
        m.rally = rally;
    }
    int ticks = 0;
    while (!missiles.all().empty() && ++ticks < 1000) {
        missiles.tick(1.0f / rate, kHero, kHero, g_open, g_met, [](const Missile&) {});
        if (static_cast<float>(ticks) < rate) continue;
        for (const Missile& m : missiles.all()) CHECK(rac3::length(m.position - rally) < 8.0f);
    }
    CHECK(static_cast<float>(ticks) / rate > 2.0f && static_cast<float>(ticks) / rate < 2.55f);
}

}  // namespace

int main() {
    for (const float rate : {50.0f, 60.0f}) {
        check_flight(rate);
        check_life(rate);
        check_wall(rate);
        check_rally(rate);
    }
    check_delay();
    check_edges();
    check_ground();
    check_pull();
    return report();
}
