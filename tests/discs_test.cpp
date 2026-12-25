// SPDX-License-Identifier: GPL-3.0-or-later
// The Disc Blade Gun's discs in flight, at both games' tick rates, and what is drawn around them.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "weapons/disc_blade/looks.hpp"

using namespace rac3;
using namespace rac3::disc_blade;

namespace {

bool near(float a, float b, float slack) { return std::fabs(a - b) <= slack; }

struct Foe {
    Vec at;
    float health = 100.0f;
    bool breakable = false;
    int hits = 0;
};

// A room from x 500 to `far`, with a floor and nothing on its other sides. Everyone in it is a ball of radius 0.5.
struct Room final : Arena {
    float far = 1e9f, floor = -1e9f;
    std::vector<Foe> foes;
    int walls = 0, bodies = 0, bursts = 0, touches = 0;
    std::vector<float> damages, reaches;

    static Target name(std::size_t i) { return {static_cast<int>(i), 7}; }
    bool wall(Vec from, Vec to, Vec& normal, float& part) const {
        part = 2.0f;
        if (from.x < far && to.x >= far) part = (far - from.x) / (to.x - from.x), normal = {-2, 0, 0};
        if (from.z > floor && to.z <= floor) {
            const float down = (from.z - floor) / (from.z - to.z);
            if (down < part) part = down, normal = {0, 0, 1};
        }
        return part <= 1.0f;
    }
    bool wall(Vec from, Vec to, Vec& normal) override {
        float part = 0.0f;
        return wall(from, to, normal, part);
    }
    bool meet(Vec from, Vec to, Target ignored, Meeting& m) override {
        float part = 0.0f;
        const bool any = wall(from, to, m.normal, part);
        if (any) m.point = from + (to - from) * part, m.kind = Meeting::Kind::Level, m.moby = {};
        for (std::size_t i = 0; i < foes.size(); ++i) {
            if (static_cast<int>(i) == ignored.slot || foes[i].health <= 0.0f) continue;
            if (length(foes[i].at - to) > 0.5f) continue;
            m.point = to, m.normal = from - to, m.moby = name(i);
            m.kind = foes[i].breakable ? Meeting::Kind::Breakable : Meeting::Kind::Enemy;
            return true;
        }
        return any;
    }
    bool chase(Target t, Vec& aim) override {
        const Foe& f = foes[static_cast<std::size_t>(t.slot)];
        aim = f.at;
        return f.health > 0.0f;
    }
    std::vector<Target> enemies(Vec centre, float reach) override {
        std::vector<Target> all;
        for (std::size_t i = 0; i < foes.size(); ++i) {
            if (!foes[i].breakable && foes[i].health > 0.0f && length(foes[i].at - centre) < reach + 0.5f) all.push_back(name(i));
        }
        return all;
    }
    bool hurt(Vec at, float reach, float damage, Vec, Target met) override {
        bool any = false;
        damages.push_back(damage), reaches.push_back(reach);
        for (std::size_t i = 0; i < foes.size(); ++i) {
            if (static_cast<int>(i) != met.slot && length(foes[i].at - at) > reach + 0.5f) continue;
            if (foes[i].health <= 0.0f) continue;
            foes[i].health -= damage, ++foes[i].hits, any = true;
        }
        touches += any;
        return any;
    }
    void glance(const Disc&, const Meeting& m) override { ++(m.kind == Meeting::Kind::Enemy ? bodies : walls); }
    void burst(const Disc&) override { ++bursts; }
};

constexpr Vec kHero = {500, 500, 100}, kSide = {0, 1, 0};

struct Run {
    explicit Run(const Pace& pace, std::size_t at_level, std::uint32_t seed = 1) : discs(pace, seed), level(at_level) {}
    void launch(Vec way = {1, 0, 0}, Target target = {}) {
        discs.launch(level, kHero, way * (level == 4 ? kLastSpeed : kSpeed), kSide, nullptr, target);
    }
    int until_gone(int most = 2000) {
        int ticks = 0;
        while (!discs.all().empty() && ticks < most) tick(), ++ticks;
        return ticks;
    }
    void tick() { discs.tick(kHero, kSide, aiming, level, 100.0f, room); }
    Discs discs;
    Room room;
    std::size_t level;
    bool aiming = false;
};

// Nothing in its way: it falls for a while, and ends by its age or its distance.
void check_flight(const Pace& pace) {
    Run first(pace, 0);
    first.launch();
    const int ticks = first.until_gone();
    CHECK(ticks == pace.life + 1 && first.room.bursts == 1);  // 0.35 a tick is not 81 units by then
    CHECK(first.room.damages.size() == 1 && first.room.damages[0] == 1.0f && first.room.reaches[0] == 0.75f);

    for (const bool aiming : {false, true}) {
        Run r(pace, 0);
        r.aiming = aiming;
        r.launch();
        for (int i = 0; i < 60; ++i) r.tick();
        const Disc& d = r.discs.all()[0];
        CHECK(near(d.velocity.z, aiming ? 0.0f : -pace.fall * static_cast<float>(pace.fall_ticks), 1e-4f));
        CHECK(near(d.position.x, kHero.x + 60 * kSpeed, 0.01f) && near(d.scale, 0.023f, 1e-5f));
        // Its axes stay a right-handed set of unit vectors.
        CHECK(near(length(d.forward), 1, 1e-3f) && near(length(d.normal), 1, 1e-3f) && near(dot(d.forward, d.normal), 0, 1e-2f));
        CHECK(near(dot(cross(d.forward, d.side), d.normal), 1, 1e-2f));
    }

    Run last(pace, 4);
    last.launch();
    const int far = last.until_gone();
    CHECK(near(static_cast<float>(far), 81.0f / kLastSpeed + 2.0f, 1.5f));  // straight and fast
    CHECK(last.room.damages.size() == 1 && last.room.damages[0] == 50.0f && last.room.reaches[0] == 4.0f);
    Run third(pace, 2);
    third.launch({0, 0, 1});
    third.until_gone();
    CHECK(third.room.damages.empty() && third.room.bursts == 1);  // V3's end hurts nobody
}

// Off a wall ahead and the floor.
void check_bounces(const Pace& pace) {
    for (const std::size_t level : {0u, 1u, 2u, 3u}) {
        Run r(pace, level);
        r.room.far = 510.0f, r.room.floor = 99.0f;
        r.launch();
        const int ticks = r.until_gone();
        // It goes back past him, and V4's far enough to end by that.
        CHECK(level == 3 ? ticks > pace.life + 1 : ticks == pace.life + 1);
        CHECK(r.room.walls >= 2 && r.room.walls < 12 && r.room.bodies == 0);
        // From V3 on it hurts at walls as well.
        CHECK(r.room.damages.size() == (level < 2 ? 1u : static_cast<std::size_t>(r.room.walls) + (level == 3)));
    }
    Run r(pace, 0);
    r.room.far = 510.0f;
    r.aiming = true;
    r.launch();
    for (int i = 0; i < 40; ++i) r.tick();
    CHECK(near(r.discs.all()[0].velocity.x, -kSpeed, 1e-4f) && r.discs.all()[0].position.x < 510.0f);
}

void check_enemies(const Pace& pace) {
    // V1 and V2 end on the first enemy or crate, and hurt it.
    for (const bool breakable : {false, true}) {
        Run r(pace, 0);
        r.aiming = true;
        r.room.foes = {{{510, 500, 100}}, {{513, 500, 100}}};
        r.room.foes[0].breakable = breakable;
        r.launch();
        CHECK(r.until_gone() < 40);
        CHECK(r.room.foes[0].hits >= 1 && r.room.foes[0].health <= 0.0f && r.room.foes[1].hits == 0);
        CHECK(r.room.walls == 0 && r.room.bodies == 0 && r.room.bursts == 1);
    }
    // Homing: thrown up at 60 degrees, it comes down on its target.
    for (const std::size_t level : {0u, 1u, 2u, 3u, 4u}) {
        Run r(pace, level);
        r.room.foes = {{{512, 503, 100}, 50.0f}};
        r.launch(level == 4 ? Vec{1, 0, 0} : turned({1, 0, 0}, kSide, -1.0559f), Room::name(0));
        r.until_gone();
        CHECK(r.room.foes[0].hits == 1);
    }
    // V2 goes for an enemy near where it bounced, V1 does not.
    for (const std::size_t level : {0u, 1u}) {
        Run r(pace, level);
        r.aiming = true;
        r.room.far = 510.0f;
        r.room.foes = {{{505, 506, 100}, 50.0f}};
        r.launch();
        r.until_gone();
        CHECK(r.room.foes[0].hits == (level == 1 ? 1 : 0));
    }
    // V3 goes through all of a group, one after the other, and never meets one twice in a row.
    Run r(pace, 2);
    r.aiming = true;
    r.room.foes = {{{510, 500, 100}, 50.0f}, {{514, 503, 100}, 50.0f}, {{511, 507, 101}, 50.0f}, {{506, 504, 100}, 50.0f}};
    r.launch();
    r.until_gone();
    for (const Foe& f : r.room.foes) CHECK(f.hits == 1);
    CHECK(r.room.bodies == 4 && r.room.bursts == 1);
    // What does not die is claimed: it goes on to the others first.
    Run tough(pace, 3);
    tough.aiming = true;
    tough.room.foes = {{{510, 500, 100}, 1e6f}, {{514, 503, 100}, 1e6f}, {{511, 507, 101}, 1e6f}};
    tough.launch();
    for (int i = 0; i < 80; ++i) tough.tick();
    for (const Foe& f : tough.room.foes) CHECK(f.hits >= 1);
}

// V5's split, never into more than 15 or a few over, and all of it ends.
void check_split(const Pace& pace) {
    int most = 0, split = 0;
    for (std::uint32_t seed = 1; seed <= 20; ++seed) {
        Run r(pace, 4, seed);
        r.room.far = 515.0f;
        for (int i = 0; i < 12; ++i) r.room.foes.push_back({{505.0f + static_cast<float>(i % 4) * 3.0f, 494.0f + static_cast<float>(i / 4) * 5.0f, 100}, 1e6f});
        int made = 0;
        for (int i = 0; i < 1500; ++i) {
            if (i < 300 && i % 30 == 0) r.launch({1, 0.1f, 0}), ++made;
            r.tick();
            most = std::max(most, static_cast<int>(r.discs.all().size()));
            for (const Disc& d : r.discs.all()) CHECK(std::isfinite(length(d.position)) && length(d.velocity) < 0.71f);
        }
        CHECK(r.discs.all().empty() && r.room.bursts >= made);
        split += r.room.bursts - made;
    }
    CHECK(split > 20 && most <= 25);
}

struct Count final : Particles {
    int embers = 0, sparks = 0, streaks = 0, flares = 0;
    void add(const Ember&) override { ++embers; }
    void add(const Fade&) override {}
    void add(const Flame&) override {}
    void add(const Flare&) override { ++flares; }
    void add(const Streak&) override { ++streaks; }
    void add(const Spark&) override { ++sparks; }
    void add(const Dome&) override {}
};

void check_looks() {
    const auto all = own_pictures();
    CHECK(all.size() == kArts);
    for (const EffectPicture& p : all) CHECK(p.valid());
    for (std::size_t level = 0; level < 5; ++level) {
        Count seen;
        Looks looks(seen);
        Run r(kNtsc, level);
        r.aiming = true;
        r.launch();
        std::size_t most = 0;
        for (int i = 0; i < 60; ++i) {
            r.tick();
            looks.begin({kHero - Vec{5, 0, -1}, {1, 0, 0}, {0, 0, 1}});
            looks.draw(r.discs.all());
            most = std::max(most, looks.quads().size());
            for (const Quad& q : looks.quads()) CHECK(q.picture >= 0 && q.picture < static_cast<int>(kArts));
        }
        const std::size_t glows = level < 4 ? 6 : 0, ribbon = level == 0 ? 0 : level < 4 ? 5 : 3;
        CHECK(most == glows + ribbon);
        CHECK(seen.embers == (level < 4 ? 180 : 0) && (seen.sparks > 10) == (level < 4));
        looks.glance(r.discs.all()[0]);
        CHECK(seen.streaks == (level < 2 ? 15 : 10) && looks.glints().size() == (level < 2 ? 0u : 4u));
        CHECK(seen.flares == (level < 2 ? 0 : 3));
        // It is all gone with the disc.
        looks.begin({kHero, {1, 0, 0}, {0, 0, 1}});
        looks.draw({});
        CHECK(looks.quads().empty() && looks.glints().empty());
        // Behind the camera there is nothing but the ribbon, and that is left out too.
        looks.begin({kHero + Vec{400, 0, 0}, {1, 0, 0}, {0, 0, 1}});
        looks.draw(r.discs.all());
        CHECK(looks.quads().empty());
    }
}

}  // namespace

int main() {
    for (const Pace& pace : {kPal, kNtsc}) {
        check_flight(pace);
        check_bounces(pace);
        check_enemies(pace);
        check_split(pace);
    }
    check_looks();
    return report();
}
