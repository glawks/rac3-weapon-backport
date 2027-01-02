// SPDX-License-Identifier: GPL-3.0-or-later
// The Qwack-O-Ray's ray, its ducks and eggs at each level, and their looks.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "weapons/qwack_o_ray/balance_rac3.hpp"
#include "weapons/qwack_o_ray/flock.hpp"
#include "weapons/qwack_o_ray/looks.hpp"
#include "weapons/qwack_o_ray/parts.hpp"
#include "weapons/qwack_o_ray/ray.hpp"

using namespace rac3;
namespace qwack = rac3::qwack_o_ray;
using Event = qwack::FlockEvent::Kind;

namespace {

struct Hurt {
    int slot;
    float damage;
};

// A floor at 100, and a wall at x = 540.
struct FakeField final : qwack::Field {
    std::vector<qwack::Foe> all;
    std::vector<Hurt> hurts;
    int cries[5] = {}, around = 0, pecks = 0;
    float around_damage = 0.0f, peck_damage = 0.0f;
    bool liquid = false;

    void foe(int slot, Vec at, bool crate = false) { all.push_back({{slot, 7}, at, at + Vec{0, 0, 1}, 0.5f, at + Vec{0, 0, 0.5f}, crate}); }
    bool meets(Vec from, Vec to, Contact& c) override { return wall(from, to, c); }
    bool wall(Vec from, Vec to, Contact& c) override {
        if (to.x > 540.0f && from.x <= 540.0f) return c = {from + (to - from) * ((540.0f - from.x) / (to.x - from.x)), -1, {-1, 0, 0}}, true;
        if (to.z < 100.0f && from.z >= 100.0f) return c = {from + (to - from) * ((from.z - 100.0f) / (from.z - to.z)), -1, {0, 0, 1}}, true;
        return false;
    }
    Swept sweep(const Sweep& s) override {
        Swept out;
        if (s.to.z - s.radius >= 100.0f || s.velocity.z >= 0.0f) return out;
        out.hit = true, out.at = {s.to.x, s.to.y, 100.0f + s.radius}, out.normal = {0, 0, 1};
        out.velocity = s.velocity * s.keep, out.velocity.z = -out.velocity.z;
        out.surface = 5;
        return out;
    }
    const std::vector<qwack::Foe>& foes() override { return all; }
    bool follow(Target t, Vec& aim) override {
        for (const qwack::Foe& f : all) {
            if (f.target.slot == t.slot) return aim = f.aim, true;
        }
        return false;
    }
    bool hazard(Vec) override { return liquid; }
    void hurt(int slot, float damage, Vec, Vec) override { hurts.push_back({slot, damage}); }
    void hurt_around(Vec, float reach, float damage) override {
        CHECK(reach == 3.0f);
        ++around, around_damage = damage;
    }
    void peck(Vec, float reach, float damage) override {
        CHECK(reach == 2.0f);
        ++pecks, peck_damage = damage;
    }
    void cry(qwack::Cry c, bool, Vec) override { ++cries[static_cast<int>(c)]; }
};

// Far off, so that no duck runs from him.
qwack::Master hero(Vec at = {480, 500, 100}) { return {at, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, false}; }

void step(qwack::Flock& f, std::size_t level, FakeField& field, int ticks, const qwack::Master& who = hero()) {
    for (int i = 0; i < ticks; ++i) f.step(level, qwack::kRac3Balance, who, field);
}
int count(const qwack::Flock& f, Event kind) {
    return static_cast<int>(std::count_if(f.events().begin(), f.events().end(), [&](const qwack::FlockEvent& e) { return e.kind == kind; }));
}

void plain_ducks(bool pal) {
    const qwack::Pace pace{pal};
    FakeField field;
    qwack::Flock one(pace);
    one.hatch({500, 500, 103}, 0, field);
    CHECK(one.ducks().size() == 1 && one.ducks()[0].kind == qwack::Kind::Plain && count(one, Event::Hatches) == 1);
    step(one, 0, field, 1);
    CHECK(one.ducks()[0].at.z == 100.0f);  // on the ground at once
    // V1's lay no eggs, and go after 1400 ticks.
    step(one, 0, field, pace.ticks(1400) - 2);
    CHECK(one.ducks().size() == 1 && one.eggs().empty() && field.cries[0] == 0 && length(one.ducks()[0].at - Vec{500, 500, 100}) < 15.0f);
    step(one, 0, field, 2);
    CHECK(one.ducks().empty() && count(one, Event::DuckEnds) == 1 && field.around == 0 && field.cries[1] == 1);

    // V2's do. An egg hurts who comes near, once it has lain a while, or goes off by itself.
    qwack::Flock two(pace);
    for (int i = 0; i < 12; ++i) two.hatch({500.0f + static_cast<float>(i), 500, 100}, 1, field);
    std::size_t most = 0;
    for (int i = 0; i < 900; ++i) {
        step(two, 1, field, 1);
        most = std::max(most, two.eggs().size());
        for (const qwack::Egg& e : two.eggs()) CHECK(e.at.z > 99.9f && std::fabs(length(e.x) - 1.0f) < 1e-3f);
    }
    CHECK(most > 0 && most <= qwack::kMostEggs && field.hurts.empty() && count(two, Event::EggBursts) > 0 && field.cries[2] > 0);
    for (int i = 0; i < 12; ++i) field.foe(20 + i, {500.0f + static_cast<float>(i), 501, 100});
    step(two, 1, field, 600);
    CHECK(!field.hurts.empty() && field.hurts[0].damage == 75.0f);

    // No more than twelve at once: the oldest goes.
    two.forget_events();
    const std::size_t out = two.ducks().size();
    for (std::size_t i = out; i < 13; ++i) two.hatch({500, 500, 100}, 1, field);
    CHECK(two.ducks().size() == 12 && count(two, Event::DuckEnds) == 1);
    // One over a pit or in a liquid goes.
    field.liquid = true;
    step(two, 1, field, 10);
    CHECK(two.ducks().empty());
    // One runs from him.
    field.liquid = false;
    qwack::Flock shy(pace);
    shy.hatch({500, 500, 100}, 0, field);
    step(shy, 0, field, 600, hero({500.5f, 500, 100}));
    CHECK(length(shy.ducks()[0].at - Vec{500.5f, 500, 100}) > 1.9f);
}

void runners(bool pal) {
    FakeField field;
    field.foe(5, {512, 500, 100}), field.foe(6, {500, 502, 100}, true);
    qwack::Flock f(qwack::Pace{pal});
    f.hatch({500, 500, 100}, 3, field);
    CHECK(f.ducks()[0].kind == qwack::Kind::Runner);
    int ticks = 0;
    while (!f.ducks().empty() && ticks < 6000) step(f, 3, field, 1), ++ticks;
    // It runs at the enemy, not the crate, and blows up there for a fifth.
    CHECK(f.ducks().empty() && field.around == 1 && std::fabs(field.around_damage - 25.0f) < 1e-3f && count(f, Event::DuckEnds) == 1);
    for (const qwack::FlockEvent& e : f.events()) {
        if (e.kind == Event::DuckEnds) CHECK(length(e.at - Vec{512, 500, 100}) < 1.5f && e.duck == qwack::Kind::Runner);
    }
    // With nobody there it stays.
    field.all.clear();
    f.hatch({500, 500, 100}, 3, field);
    step(f, 3, field, 3000);
    CHECK(f.ducks().size() == 1 && field.around == 1);
}

void blitzer(bool pal) {
    FakeField field;
    qwack::Flock f(qwack::Pace{pal});
    f.hatch({500, 500, 100}, 4, field), f.hatch({502, 500, 100}, 4, field);
    // One alone. The next is as V4's.
    CHECK(f.ducks()[0].kind == qwack::Kind::Blitzer && f.ducks()[1].kind == qwack::Kind::Runner);
    const Vec home = qwack::place_beside(hero());
    step(f, 4, field, 1200);
    CHECK(length(f.ducks()[0].at - home) < 1.5f);
    // It goes for an enemy, pecks it eleven times and blows up.
    field.foe(5, {490, 500, 100});
    int ticks = 0;
    const auto there = [&] { return std::any_of(f.ducks().begin(), f.ducks().end(), [](const qwack::Duck& d) { return d.kind == qwack::Kind::Blitzer; }); };
    while (there() && ticks < 3000) step(f, 4, field, 1), ++ticks;
    CHECK(!there() && field.pecks == 11 && std::fabs(field.peck_damage - 30.0f) < 1e-3f && std::fabs(field.around_damage - 30.0f) < 1e-3f);
}

void ray() {
    qwack::Ray r;
    const Vec from = {500, 500, 101}, barrel = {1, 0, 0};
    for (int i = 0; i < 100; ++i) r.shine(from, barrel, 12.0f, nullptr, false, false);
    CHECK(r.on() && r.points()[0].x == 500.0f && std::fabs(r.points()[11].x - 511.0f) < 0.1f && std::fabs(r.points()[11].z - 101.0f) < 0.05f);
    // The tube widens, and up to three rings run along it.
    const auto wide = [&](std::size_t i) { return length(r.rings()[i][3] - r.points()[i]); };
    CHECK(wide(11) > wide(5) && wide(5) > wide(1) && std::any_of(r.pulses().begin(), r.pulses().end(), [](const qwack::Pulse& p) { return p.on; }));
    // Its end bends to an enemy at the side.
    const Vec foe = {508, 503, 100};
    for (int i = 0; i < 200; ++i) r.shine(from, barrel, 8.5f, &foe, true, true);
    CHECK(length(r.points()[11] - foe) < 2.5f && r.points()[11].y > 500.5f);
    r.stop();
    CHECK(!r.on());
}

void looks() {
    for (const std::size_t level : {std::size_t{0}, std::size_t{2}, std::size_t{3}, std::size_t{4}}) {
        const qwack::Pace pace{false};
        FakeField field;
        field.foe(5, {506, 500, 100});
        qwack::Flock f(pace);
        qwack::Looks l(pace);
        qwack::Ray r;
        const qwack::Points points;
        struct None final : Particles {
            void add(const Ember&) override {}
            void add(const Fade&) override {}
            void add(const Flame&) override {}
            void add(const Flare&) override {}
            void add(const Streak&) override {}
            void add(const Dome&) override {}
        } none;
        Blasts blasts(none);
        for (int i = 0; i < 3; ++i) f.hatch({503.0f + static_cast<float>(i), 500, 100}, level, field);
        const Vec from = {500, 500, 101}, target = {506, 500, 101}, eye = {495, 500, 103};
        std::size_t most = 0, feathers = 0;
        const auto ground = [](Vec at, float, Vec& place, Vec& normal) { return place = {at.x, at.y, 100}, normal = {0, 0, 1}, true; };
        for (int i = 0; i < 1600; ++i) {
            f.step(level, qwack::kRac3Balance, hero(), field);
            r.shine(from, {1, 0, 0}, 6.0f, i % 2 != 0 ? &target : nullptr, level == 4, false);
            l.start({eye, {1, 0, 0}, {0, 0, 1}});
            l.ray(r, from, {1, 0, 0}, &target, level == 4);
            l.flock(f, points, level, ground, blasts);
            f.forget_events();
            l.finish();
            most = std::max(most, l.quads().size()), feathers = std::max(feathers, l.feathers().size());
            for (const Quad& q : l.quads()) {
                CHECK(q.picture >= 0 && q.picture < static_cast<int>(qwack::kArts) && !q.hides);
                for (const Quad::Corner& c : q.corners) CHECK(std::isfinite(c.at.x + c.at.y + c.at.z + c.uv.u + c.uv.v));
            }
            for (const qwack::Feather& w : l.feathers()) CHECK(std::isfinite(w.at.z) && w.opacity >= 0.0f && std::fabs(length(w.z) - 1.0f) < 1e-3f);
        }
        CHECK(most > 200 && most <= qwack::kMostQuads && feathers > 0);
        l.clear();
        CHECK(l.quads().empty() && l.feathers().empty());
    }
    for (const EffectPicture& p : qwack::own_pictures()) CHECK(p.valid());
}

void points() {
    qwack::Points::Table t;
    for (std::size_t m = 0; m < t.size(); ++m) {
        for (std::size_t p = 0; p < qwack::kPoints; ++p) t[m][p] = {{static_cast<float>(p), 0, 0}, {static_cast<float>(p), 1, 0}};
    }
    qwack::Points some;
    CHECK(some.at(14, 5, 3.0f).z > 0.4f);
    some.use(qwack::Points::from_file(qwack::Points::file(t)));
    CHECK(some.at(3, 2, 1.0f).x == 3.0f && std::fabs(some.at(3, 2, 1.0f).y - 0.5f) < 1e-6f && some.at(3, 2, 99.0f).y == 1.0f);
}

}  // namespace

int main() {
    for (const bool pal : {false, true}) plain_ducks(pal), runners(pal), blitzer(pal);
    ray();
    looks();
    points();
    return report();
}
