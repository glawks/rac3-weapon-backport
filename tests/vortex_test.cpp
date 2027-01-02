// SPDX-License-Identifier: GPL-3.0-or-later
// The Suck Cannon's vortex, what comes in on it, its shots, and that all of it can be drawn.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

#include "weapons/suck_cannon/balance.hpp"
#include "weapons/suck_cannon/gun.hpp"
#include "weapons/suck_cannon/looks.hpp"
#include "weapons/suck_cannon/reel.hpp"
#include "weapons/suck_cannon/shots.hpp"
#include "weapons/suck_cannon/vortex.hpp"

using rac3::Contact;
using rac3::Pose;
using rac3::Target;
using rac3::Vec;
namespace cannon = rac3::suck_cannon;

namespace {

constexpr Vec kMuzzle = {500, 500, 101}, kAhead = {1, 0, 0}, kUp = {0, 0, 1};
const cannon::Vortex::Wall kOpen = [](Vec, Vec, Vec&) { return false; };

struct FakeCatcher final : cannon::Catcher {
    std::vector<cannon::Prey> all;
    std::vector<int> order;
    bool breaks = false;

    std::vector<cannon::Prey> prey() override { return all; }
    bool take(const cannon::Prey& p, std::vector<Pose>& parts) override {
        parts = {{p.centre, {}, 0.5f}};
        all.erase(std::remove_if(all.begin(), all.end(), [&](const cannon::Prey& o) { return o.target.slot == p.target.slot; }), all.end());
        return true;
    }
    bool put(const cannon::Prey&, const std::vector<Pose>& parts) override {
        CHECK(parts.size() == 1 && std::isfinite(length(parts[0].place)) && parts[0].scale > 0.0f);
        return !breaks;
    }
    void swallow(const cannon::Prey& p) override { order.push_back(p.thing); }
};

struct FakeField final : cannon::Field {
    struct Hurt {
        Vec at;
        float reach, damage;
        int direct;
    };
    float wall = 1e9f;
    int moby = -1;
    bool there = true;
    Vec aim{};
    std::vector<Hurt> hurts;

    bool meets(Vec from, Vec to, float, Contact& c) override {
        if (from.x > wall || to.x < wall) return false;
        c = {{wall, to.y, to.z}, moby, {-1, 0, 0}};
        return true;
    }
    bool follow(Target, Vec& at) override { return at = aim, there; }
    void hurt(Vec at, float reach, int direct, float damage, Vec way) override {
        CHECK(std::fabs(length(way) - 1.0f) < 1e-3f);
        hurts.push_back({at, reach, damage, direct});
    }
};

struct Counter final : rac3::Particles {
    int debris = 0;
    void add(const rac3::Ember&) override {}
    void add(const rac3::Fade&) override {}
    void add(const rac3::Flame&) override {}
    void add(const rac3::Flare&) override {}
    void add(const rac3::Streak&) override {}
    void add(const rac3::Dome&) override {}
    void add(const rac3::Debris&) override { ++debris; }
};

void check_vortex(bool pal) {
    cannon::Vortex v(cannon::Pace{pal});
    CHECK(!v.seen());
    for (int i = 0; i < 90; ++i) v.suck(kMuzzle, kAhead, kUp, 0, kOpen);
    CHECK(v.open() && v.strength()[0] == 360 && v.strength()[9] == 72);
    for (std::size_t i = 1; i < cannon::kRings; ++i) {
        const float apart = length(v.centres()[i] - v.centres()[i - 1]);
        CHECK(apart > 0.7f && apart < 1.6f && std::fabs(v.centres()[i].x - kMuzzle.x - static_cast<float>(i)) < 1.0f);
    }
    CHECK(length(v.points()[9][0] - v.centres()[9]) > 1.7f && length(v.points()[9][0] - v.centres()[9]) < 2.1f);
    CHECK(v.riders().size() > 50 && v.riders().size() <= 205);
    for (const cannon::Rider& r : v.riders()) CHECK(std::isfinite(length(r.at)) && length(r.at - kMuzzle) < 15.0f && r.size > 0.0f);

    // He turns about at once: it bends after him, and stays one.
    for (int i = 0; i < 60; ++i) {
        v.suck(kMuzzle, {0, 1, 0}, kUp, 4, kOpen);
        for (std::size_t k = 1; k < cannon::kRings; ++k) CHECK(length(v.centres()[k] - v.centres()[k - 1]) < 3.0f);
    }
    CHECK(v.centres()[5].y - kMuzzle.y > 4.0f);

    // Behind a wall it fades.
    const cannon::Vortex::Wall wall = [](Vec, Vec, Vec& at) { return at = kMuzzle + Vec{0, 4.5f, 0}, true; };
    for (int i = 0; i < 20; ++i) v.suck(kMuzzle, {0, 1, 0}, kUp, 4, wall);
    CHECK(v.strength()[3] == 32 && v.strength()[4] == 0 && v.strength()[9] == 0);
    int ticks = 0;
    while (v.seen() && ticks < 200) v.release(), ++ticks;
    CHECK(ticks > 20 && ticks < 90 && !v.open());
}

void check_reel(bool pal) {
    cannon::Vortex v(cannon::Pace{pal});
    for (int i = 0; i < 30; ++i) v.suck(kMuzzle, kAhead, kUp, 0, kOpen);
    cannon::Reel reel(cannon::Pace{pal});
    FakeCatcher c;
    c.all = {{{1, 1}, true, 500, v.centres()[8], 0.5f}, {{2, 2}, false, 77, v.centres()[2], 0.5f}, {{3, 3}, true, 501, kMuzzle + Vec{0, 8, 0}, 0.5f}};
    // The near one first, one at a look. The one beside the vortex stays.
    for (int i = 0; i < 3; ++i) reel.grab(v, 10, c);
    CHECK(c.all.size() == 1 && c.all[0].target.slot == 3 && reel.reeling());
    int ticks = 0;
    for (; reel.reeling() && ticks < 300; ++ticks) reel.tick(kMuzzle, c);
    CHECK(ticks > 10 && ticks < 120 && (c.order == std::vector<int>{77, 500}) && reel.held() == c.order);
    // First in, first out. Nothing more than it holds.
    c.all = {{{4, 4}, true, 502, v.centres()[4], 0.5f}};
    reel.grab(v, 2, c);
    CHECK(!reel.reeling());
    int thing = 0;
    CHECK(reel.take_out(thing) && thing == 77 && reel.take_out(thing) && thing == 500 && !reel.take_out(thing));
    // What breaks on its way does not count.
    reel.grab(v, 2, c);
    c.breaks = true;
    reel.tick(kMuzzle, c);
    CHECK(!reel.reeling() && reel.held().empty());
    reel.put_in(500), reel.lose_last(), reel.lose_last();
    CHECK(reel.held().empty());
}

void check_shots(bool pal) {
    const cannon::Pace pace{pal};
    const auto flown = [&](int thing, std::size_t level, FakeField& f, Target target, int most, std::vector<cannon::ShotEvent>& events) {
        cannon::Shots s(pace);
        s.shoot(thing, level, kMuzzle, kAhead, kAhead, kUp, target);
        int ticks = 0;
        while (!s.all().empty() && ticks < most) {
            s.step(7.0f, f), ++ticks;
            events.insert(events.end(), s.events().begin(), s.events().end());
            for (const cannon::Shot& o : s.all()) {
                CHECK(std::isfinite(length(o.at)) && std::fabs(length(o.x) - 1.0f) < 1e-3f && std::fabs(dot(o.x, o.y)) < 1e-3f && o.size <= 1.0f);
            }
        }
        return ticks;
    };
    std::vector<cannon::ShotEvent> events;
    // On a wall 20 away a crate breaks after half a second, and hurts all within a unit.
    FakeField f;
    f.wall = 520.0f;
    const int ticks = flown(500, 3, f, {}, 500, events);
    CHECK(ticks >= pace.ticks(28) && ticks <= pace.ticks(32) && f.hurts.size() == 1 && f.hurts[0].reach == 1.0f && f.hurts[0].damage == 7.0f);
    CHECK(events.size() == 1 && events[0].kind == cannon::ShotEvent::Kind::Ends && events[0].thing == 500 && events[0].id != 0);
    // So does an enemy at V1. From V2 on it comes off the wall and flies on for 151 ticks.
    events.clear(), f.hurts.clear();
    flown(77, 0, f, {}, 500, events);
    CHECK(events.size() == 1 && f.hurts.size() == 1);
    events.clear(), f.hurts.clear();
    CHECK(flown(77, 1, f, {}, 500, events) == 151 && events.size() == 2 && events[0].kind == cannon::ShotEvent::Kind::Ricochets);
    CHECK(events[1].at.x < 490.0f && f.hurts.size() == 1);
    // Something alive it always hits.
    events.clear(), f.hurts.clear(), f.moby = 12;
    flown(77, 3, f, {}, 500, events);
    CHECK(events.size() == 1 && f.hurts[0].direct == 12);
    // It bends towards its target, and flies straight on when that is gone.
    FakeField g;
    g.aim = {512, 503, 101};
    cannon::Shots s(pace);
    s.shoot(500, 0, kMuzzle, kAhead, kAhead, kUp, {5, 5});
    for (int i = 0; i < pace.ticks(15); ++i) s.step(1.0f, g);
    CHECK(s.all()[0].at.y > 501.5f);
    const float y = s.all()[0].at.y;
    g.there = false;
    s.step(1.0f, g), s.step(1.0f, g);
    CHECK(std::fabs(s.all()[0].at.y - y) < 0.3f && !s.all()[0].target);
    // V5's comets blow up over three units, and just go out with nothing in their way.
    events.clear(), f.hurts.clear();
    flown(77, 4, f, {}, 500, events);
    CHECK(events.size() == 1 && events[0].comet && f.hurts[0].reach == 3.0f);
    FakeField open;
    events.clear();
    CHECK(flown(77, 4, open, {}, 500, events) == 96 && events.empty() && open.hurts.empty());
}

// Everything at once, at each level: no quad that is not a number, and none too many.
void check_looks(bool pal) {
    const cannon::Pace pace{pal};
    for (std::size_t level = 0; level < cannon::kLevels; ++level) {
        cannon::Vortex v(pace);
        cannon::Shots s(pace);
        cannon::Looks looks(pace);
        Counter particles;
        rac3::Blasts blasts(particles);
        FakeField f;
        f.wall = 512.0f;
        std::size_t most = 0;
        for (int i = 0; i < 240; ++i) {
            i < 120 ? v.suck(kMuzzle, kAhead, kUp, level, kOpen) : v.release();
            if (i > 120 && i % 25 == 0) s.shoot(i % 2 == 0 ? 500 : 77, level, kMuzzle, kAhead, kAhead, kUp, {});
            s.step(1.0f, f);
            looks.start({{494, 499, 103}, unit(Vec{1, 0.1f, -0.2f}), unit(Vec{0.2f, 0, 1})});
            looks.vortex(v, level);
            if (i % 30 == 0) looks.mouth(kMuzzle);
            looks.shots(s, blasts, particles);
            looks.finish();
            most = std::max(most, looks.quads().size());
            for (const rac3::Quad& q : looks.quads()) {
                CHECK(q.picture >= 0 && q.picture < static_cast<int>(cannon::kArts) && !q.hides);
                for (const rac3::Quad::Corner& c : q.corners) CHECK(std::isfinite(length(c.at)) && std::isfinite(c.uv.u) && std::isfinite(c.uv.v));
            }
        }
        CHECK(most > 150 && most <= cannon::kMostQuads);
        CHECK(level == 4 || particles.debris > 0);
        for (int i = 0; i < 120; ++i) v.release(), s.clear(), looks.start({{494, 499, 103}, {1, 0, 0}, kUp}), looks.vortex(v, level), looks.shots(s, blasts, particles), looks.finish();
        CHECK(looks.quads().empty());
    }
}

void check_gun() {
    cannon::Gun gun;
    gun.unfold = 0.5f, gun.rest = 1.0f, gun.sucks = 0.3f;
    cannon::GunMotion motion;
    CHECK(motion.tick(gun, 0.02f, 0.1f, false).clip == 0 && motion.tick(gun, 0.02f, 0.6f, false).clip == 1);
    for (int i = 0; i < 40; ++i) CHECK(motion.tick(gun, 0.02f, 1.0f, true).clip == 2);
    int more = 0;
    while (motion.tick(gun, 0.02f, 2.0f, false).clip == 2 && more < 50) ++more;
    CHECK(more > 0 && more <= 15);  // to its end
    cannon::GunGlow glow(cannon::Pace{false});
    CHECK(glow.tick(3) == 120.0f);
    float low = 255.0f, high = 0.0f;
    for (int i = 0; i < 200; ++i) low = std::min(low, glow.tick(60)), high = std::max(high, glow.tick(60));
    CHECK(low < 50.0f && low >= 47.0f && high > 172.0f && high <= 175.0f);
}

}  // namespace

int main() {
    for (const bool pal : {false, true}) {
        check_vortex(pal);
        check_reel(pal);
        check_shots(pal);
        check_looks(pal);
    }
    check_gun();
    return report();
}
