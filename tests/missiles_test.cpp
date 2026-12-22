// SPDX-License-Identifier: GPL-3.0-or-later
// The missiles' flight, at both games' tick rates.
#include "check.hpp"

#include <cmath>

#include "shared/missiles.hpp"

using rac3::Missile;
using rac3::Missiles;
using rac3::Vec;

namespace {

bool near(float a, float b, float slack) { return std::fabs(a - b) <= slack; }

constexpr Vec kHero = {500, 500, 100};

void check_flight(float rate) {
    const float tick = 1.0f / rate;
    const rac3::MissileKind kind = {50, 4, 10, 360, 600, 0, 5, 60};
    Missiles missiles(7);
    const Vec course = rac3::unit({1, 2, 0.5f});
    for (int i = 0; i < 200; ++i) missiles.launch(kind, kHero, course);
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
        missiles.tick(tick, kHero, {}, [&gone](const Missile&) { ++gone; });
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
    missiles.launch({1, 4, 10, 360, 600, 0, 5, 60}, kHero, {1, 0, 0});
    int ticks = 0;
    while (!missiles.all().empty() && ticks < 1000) {
        missiles.tick(1.0f / rate, kHero, {}, [](const Missile&) {});
        ++ticks;
    }
    CHECK(ticks == static_cast<int>(rate * 5));
}

void check_delay() {
    Missiles missiles(3);
    for (int i = 0; i < 16; ++i) missiles.launch({40, 4, 10, 360, 600, 0.5f, 5, 60}, kHero, {1, 0, 0});
    int started_at[2] = {1000, 0};
    for (int i = 0; i < 40; ++i) {
        // The gun moves, and a missile leaves from where it is by then.
        const Vec gun = {500, 500 + 0.1f * static_cast<float>(i), 100};
        int waiting = 0;
        for (const Missile& m : missiles.all()) waiting += m.waiting();
        missiles.tick(1.0f / 60.0f, kHero, gun, [](const Missile&) {});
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
    missiles.launch({50, 4, 10, 360, 600, 0, 5, 60}, kHero, {0, 0, 1});
    missiles.launch({50, 4, 10, 360, 600, 0, 5, 60}, kHero, {0, 0, 0});
    missiles.tick(0.02f, kHero, {}, [](const Missile&) {});
    CHECK(missiles.all().size() == 2);
    for (const Missile& m : missiles.all()) CHECK(near(rac3::length(m.position - kHero), 1, 1e-3f));
    // Out of the level's space.
    missiles.clear();
    missiles.launch({50, 0, 0, 0, 0, 0, 5, 60}, {500, 500, 2.5f}, {0, 0, -1});
    missiles.tick(0.02f, {500, 500, 2.5f}, {}, [](const Missile&) {});
    CHECK(missiles.all().empty());
}

}  // namespace

int main() {
    for (const float rate : {50.0f, 60.0f}) {
        check_flight(rate);
        check_life(rate);
    }
    check_delay();
    check_edges();
    return report();
}
