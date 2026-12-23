// SPDX-License-Identifier: GPL-3.0-or-later
// The Rift Inducer's shots and holes, at both games' tick rates.
#include "check.hpp"

#include <cmath>
#include <cstdint>
#include <vector>

#include "weapons/rift_inducer/rifts.hpp"

using rac3::Vec;
using namespace rac3::rift_inducer;

namespace {

bool near(float a, float b, float slack) { return std::fabs(a - b) <= slack; }

// Nothing to meet but a wall where x is at least `wall`.
struct FakeWorld final : rac3::World {
    float wall = 1e9f;
    bool shot(Vec from, Vec to, rac3::Contact& c) override {
        if (to.x < wall) return false;
        c = {from + (to - from) * ((wall - from.x) / (to.x - from.x)), -1, {-3.0f, 0.0f, 0.0f}};
        return true;
    }
    bool ground(Vec, Vec, Vec&) override { return false; }
    bool find(rac3::Target, Vec&, Vec&) override { return false; }
};

constexpr Vec kHero = {500, 500, 100}, kUp = {0, 0, 1}, kSide = {0, 1, 0};

struct Run {
    explicit Run(const Pace& pace, std::uint32_t seed = 1) : rifts(pace, seed) {}
    void launch(Vec from = kHero) { rifts.launch(from, {1, 0, 0}, kUp, kSide); }
    void tick(int count = 1) {
        for (; count > 0; --count) rifts.tick(hero, world, [this](const Rift& r) { gone.push_back(r); });
    }
    int in(Rift::State state) {
        int n = 0;
        for (const Rift& r : rifts.all()) n += r.state == state;
        return n;
    }
    Rifts rifts;
    FakeWorld world;
    Vec hero = kHero;
    std::vector<Rift> gone;
};

// Opens after 0.6 seconds, 12 to 16 units out, a little to one side of its course.
void check_flight(const Pace& pace) {
    const int flight = static_cast<int>(std::lround(0.6f * pace.rate));
    float nearest = 1e9f, furthest = 0.0f, widest = 0.0f;
    for (std::uint32_t seed = 1; seed <= 300; ++seed) {
        Run run(pace, seed * 7919);
        run.launch();
        const float speed = rac3::length(run.rifts.all()[0].velocity) * pace.rate;
        CHECK(speed >= 59.99f && speed <= 80.01f);
        run.tick(flight - 1);
        CHECK(run.in(Rift::State::Flying) == 1);
        // A steady loss of speed, whatever the sway.
        const float left = rac3::length(run.rifts.all()[0].velocity) * pace.rate;
        CHECK(near(left, speed * std::pow(pace.drag, static_cast<float>(flight - 1)), 0.05f));
        run.tick();
        CHECK(run.in(Rift::State::Opening) == 1);
        const Vec flown = run.rifts.all()[0].position - kHero;
        nearest = std::fmin(nearest, flown.x), furthest = std::fmax(furthest, flown.x);
        widest = std::fmax(widest, rac3::length({0, flown.y, flown.z}));
        run.tick();
        CHECK(run.in(Rift::State::Open) == 1);
    }
    std::printf("%.0f a second: opens %.1f to %.1f out, up to %.1f aside\n", static_cast<double>(pace.rate),
                static_cast<double>(nearest), static_cast<double>(furthest), static_cast<double>(widest));
    CHECK(nearest > 10.0f && nearest < 13.0f && furthest > 14.0f && furthest < 16.5f);
    CHECK(widest > 0.2f && widest < 5.0f);
}

void check_wall(const Pace& pace) {
    Run run(pace);
    run.world.wall = 505.0f;
    run.launch();
    int ticks = 0;
    while (run.in(Rift::State::Flying) == 1 && ticks < 100) run.tick(), ++ticks;
    CHECK(ticks < 0.2f * pace.rate);
    CHECK(run.in(Rift::State::Opening) == 1);
    CHECK(near(run.rifts.all()[0].position.x, 504.5f, 1e-3f));  // half a unit off it
    const Vec there = run.rifts.all()[0].position;
    run.tick(100);
    CHECK(rac3::length(run.rifts.all()[0].position - there) == 0.0f);  // and it stays
}

// Ten seconds open, then 0.35 to close, on both.
void check_life(const Pace& pace) {
    Run run(pace);
    run.launch();
    run.tick(pace.flight + 1);
    CHECK(run.in(Rift::State::Open) == 1 && run.rifts.all()[0].radius == 0.0f);
    run.tick(60);
    CHECK(near(run.rifts.all()[0].radius, 1.5f, 1e-3f));
    run.tick(static_cast<int>(10 * pace.rate) - 60);
    CHECK(run.in(Rift::State::Open) == 1);
    run.tick();
    CHECK(run.in(Rift::State::Closing) == 1);
    const int closing = static_cast<int>(std::ceil(0.35f * pace.rate));
    run.tick(closing - 1);
    CHECK(run.in(Rift::State::Closing) == 1 && run.rifts.all()[0].radius == 0.0f && run.gone.empty());
    run.tick();
    CHECK(run.rifts.all().empty() && run.gone.size() == 1);
}

void check_left_behind(const Pace& pace) {
    Run run(pace);
    run.launch();
    run.tick(pace.flight + 1);
    const Vec at = run.rifts.all()[0].position;
    run.hero = at - Vec{29.9f, 0, 0};
    run.tick(10);
    CHECK(run.in(Rift::State::Open) == 1);
    run.hero = at - Vec{30.1f, 0, 0};
    run.tick();
    CHECK(run.in(Rift::State::Closing) == 1);
}

void check_six(const Pace& pace) {
    bool seen[kMostOpen] = {};
    for (std::uint32_t seed = 1; seed <= 200; ++seed) {
        Run run(pace, seed * 7919);
        for (int i = 0; i < 6; ++i) run.launch(), run.tick(30);
        run.tick(40);
        CHECK(run.in(Rift::State::Open) == 6 && run.gone.empty());
        for (int i = 0; i < 6; ++i) run.rifts.all()[static_cast<std::size_t>(i)].look = i;
        run.launch();
        run.tick(pace.flight);
        CHECK(run.in(Rift::State::Open) == 6 && run.gone.empty());
        run.tick();  // the seventh opens, and an old one is over at once or on the next tick
        CHECK(run.in(Rift::State::Open) == 6);
        run.tick();
        CHECK(run.in(Rift::State::Open) == 6 && run.rifts.all().size() == 6 && run.gone.size() == 1);
        if (run.gone.size() == 1) seen[run.gone[0].look] = true;
        // Its place is free again only for the seventh: an eighth pushes out another.
        run.launch();
        run.tick(pace.flight + 2);
        CHECK(run.in(Rift::State::Open) == 6 && run.gone.size() == 2);
    }
    // One of the first four places.
    CHECK(seen[0] && seen[1] && seen[2] && seen[3] && !seen[4] && !seen[5]);
}

void check_edges(const Pace& pace) {
    Run run(pace);
    run.launch({1020.5f, 500, 100});
    run.tick();
    CHECK(run.rifts.all().empty() && run.gone.size() == 1);  // out of the level: no hole

    // A closed hole gives its place back, and a new level all of them.
    for (int round = 0; round < 20; ++round) {
        run.launch();
        run.tick(pace.flight + pace.open + pace.closing + 1);
        CHECK(run.rifts.all().empty());
    }
    for (int i = 0; i < 6; ++i) run.launch();
    run.tick(60);
    run.rifts.clear();
    run.gone.clear();
    for (int i = 0; i < 6; ++i) run.launch();
    run.tick(60);
    CHECK(run.in(Rift::State::Open) == 6 && run.gone.empty());
}

}  // namespace

int main() {
    for (const Pace& pace : {kPal, kNtsc}) {
        check_flight(pace);
        check_wall(pace);
        check_life(pace);
        check_left_behind(pace);
        check_six(pace);
        check_edges(pace);
    }
    return report();
}
