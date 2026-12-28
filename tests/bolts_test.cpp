// SPDX-License-Identifier: GPL-3.0-or-later
// The Rift Ripper's bolts, at both games' tick rates.
#include "check.hpp"

#include <cmath>
#include <cstdint>
#include <vector>

#include "weapons/rift_inducer/bolts.hpp"

using rac3::BoltShape;
using rac3::Glint;
using rac3::Target;
using rac3::Vec;
using namespace rac3::rift_inducer;

namespace {

constexpr Vec kHole = {100, 100, 20}, kEnemy = {103, 100, 20};
constexpr BoltShape kShape = {15, 0.05f, 0.1f, 0.3f, 20.0f, 0.4f, 0.2f, 0.3f, 0.5f, 0.2f, 0.4f};

struct FakeGame final : Struck {
    std::vector<Target> around = {{4, 44}};
    bool there = true;
    float reach = 0.0f, damage = 0.0f;
    Vec way;
    int strikes = 0, sparks = 0;
    std::vector<Target> strikeable(Vec, float r) override {
        reach = r;
        return around;
    }
    bool aim(Target, Vec& at) override {
        if (there) at = kEnemy;
        return there;
    }
    void strike(Target, Vec, Vec w, float d) override { ++strikes, way = w, damage = d; }
    void spark(const Glint& g) override {
        ++sparks;
        CHECK(g.size > 0.0f && g.size < g.size_end && g.size_end <= 3.0f && rac3::length(g.velocity) <= 6.001f);
    }
};

std::vector<Rift> hole(Rift::State state = Rift::State::Open) {
    Rift r;
    r.state = state;
    r.position = kHole;
    r.id = 7;
    return {r};
}

// Until there is a bolt.
void start(Bolts& bolts, FakeGame& game, const std::vector<Rift>& rifts) {
    for (int i = 0; i < 1000 && bolts.all().empty(); ++i) bolts.tick(rifts, true, 100.0f, kShape, game);
    CHECK(bolts.all().size() == 1);
    game.around.clear();
}

void check_who(const Pace& pace) {
    // Only at V5, and only from an open hole.
    Bolts bolts(pace, 5);
    FakeGame game;
    for (int i = 0; i < 1000; ++i) bolts.tick(hole(), false, 100.0f, kShape, game);
    for (const auto state : {Rift::State::Flying, Rift::State::Opening, Rift::State::Closing}) {
        for (int i = 0; i < 1000; ++i) bolts.tick(hole(state), true, 100.0f, kShape, game);
    }
    CHECK(bolts.all().empty() && game.strikes == 0);

    // One in 18 each tick.
    const int ticks = 60000;
    for (int i = 0; i < ticks; ++i) bolts.tick(hole(), true, 100.0f, kShape, game);
    const float each = static_cast<float>(ticks) / static_cast<float>(game.strikes);
    std::printf("%.0f a second: %.2f bolts a second for each enemy\n", static_cast<double>(pace.rate),
                static_cast<double>(pace.rate / each));
    CHECK(game.reach == 5.0f && each > 17.0f && each < 19.0f);
}

void check_hit(const Pace& pace) {
    Bolts bolts(pace, 9);
    FakeGame game;
    start(bolts, game, hole());
    for (int i = 1; i < pace.strike; ++i) bolts.tick(hole(), true, 100.0f, kShape, game);
    CHECK(game.strikes == 0 && game.sparks == 0);
    CHECK(bolts.all()[0].first[9].x < 0.9f * 3.0f);  // still on its way
    bolts.tick(hole(), true, 100.0f, kShape, game);
    CHECK(game.strikes == 1 && std::fabs(game.damage - 10.0f) < 1e-4f && std::fabs(game.way.x - 0.5f) < 1e-4f);
    CHECK(game.sparks == 11);
    const Bolt b = bolts.all()[0];
    CHECK(std::fabs(b.first[9].x - 2.7f) < 1e-3f && b.first[0].z == 0.0f && b.first[9].z == 0.0f);
    for (std::size_t i = 1; i < 9; ++i) CHECK(std::fabs(b.first[i].z) <= 0.401f);
    for (std::size_t i = 0; i < 19; ++i) CHECK(std::fabs(b.second[i].z) <= 0.501f && std::fabs(b.second[i].y) <= 0.201f);
    CHECK(b.second[19].x == 0.0f);
    int left = 0;
    while (!bolts.all().empty() && left < 100) bolts.tick(hole(), true, 100.0f, kShape, game), ++left;
    CHECK(left == kShape.life - pace.strike);
    CHECK(game.strikes == 1);
}

// The hole or the enemy goes before it hits.
void check_lost(const Pace& pace) {
    Bolts bolts(pace, 3);
    FakeGame game;
    start(bolts, game, hole());
    bolts.tick({}, true, 100.0f, kShape, game);
    CHECK(bolts.all().size() == 1 && bolts.all()[0].from.x == kHole.x);
    game.there = false;
    for (int i = 0; i < 30; ++i) bolts.tick({}, true, 100.0f, kShape, game);
    CHECK(bolts.all().empty() && game.strikes == 0);
    game.there = true;
    game.around.assign(1000, {4, 44});
    for (int i = 0; i < 10; ++i) bolts.tick(hole(), true, 100.0f, kShape, game);
    CHECK(bolts.all().size() <= 32);
    bolts.clear();
    CHECK(bolts.all().empty());
}

}  // namespace

int main() {
    for (const Pace& pace : {kPal, kNtsc}) {
        check_who(pace);
        check_hit(pace);
        check_lost(pace);
    }
    return report();
}
