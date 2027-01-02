// SPDX-License-Identifier: GPL-3.0-or-later
// The Agents of Doom's pods, how the agents walk, find enemies, shoot and blow up, and all they shoot.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <vector>

#include "weapons/agents_of_doom/agents.hpp"
#include "weapons/agents_of_doom/balance_rac3.hpp"
#include "weapons/agents_of_doom/looks.hpp"

using rac3::Contact;
using rac3::Target;
using rac3::Vec;
namespace doom = rac3::agents_of_doom;
using Doing = doom::Agent::Doing;

namespace {

struct FakeParts final : doom::Parts {
    Vec at(Part part, doom::Move, float) const override { return {0.1f, part == LeftRocket ? 0.3f : 0.0f, 0.4f}; }
} g_parts;

// A floor whose height `height` tells, and boxes standing on it.
struct FakeField final : doom::Field {
    struct Hurt {
        Vec at;
        float reach, damage;
        int direct;
    };
    struct Box {
        float x0, y0, x1, y1;
    };
    std::function<float(float, float)> height = [](float, float) { return 100.0f; };
    std::vector<Box> boxes;
    std::vector<doom::Foe> enemies;
    std::vector<Hurt> hurts, blasts;
    std::vector<doom::Noise> noises;
    bool lava = false, seen = true;

    bool solid(Vec p) const {
        return p.z < height(p.x, p.y) ||
               std::any_of(boxes.begin(), boxes.end(), [&](const Box& b) { return p.x > b.x0 && p.x < b.x1 && p.y > b.y0 && p.y < b.y1; });
    }
    bool wall(Vec from, Vec to, Contact& c) override {
        CHECK(std::isfinite(length(from)) && std::isfinite(length(to)));
        const float far = length(to - from);
        const int steps = std::max(1, static_cast<int>(far / 0.02f));
        Vec last = from;
        if (solid(from)) return false;  // starts inside: nothing is met
        for (int i = 1; i <= steps; ++i) {
            const Vec p = from + (to - from) * (static_cast<float>(i) / static_cast<float>(steps));
            if (!solid(p)) {
                last = p;
                continue;
            }
            c.moby = -1;
            const bool floor = p.z < height(p.x, p.y);
            c.point = floor && std::fabs(to.x - from.x) + std::fabs(to.y - from.y) < 1e-4f ? Vec{p.x, p.y, height(p.x, p.y)} : last;
            const bool from_above = last.z >= height(p.x, p.y) && floor;
            c.normal = from_above ? Vec{0, 0, 1} : solid({p.x, last.y, last.z}) ? Vec{p.x > last.x ? -1.0f : 1.0f, 0, 0} : Vec{0, p.y > last.y ? -1.0f : 1.0f, 0};
            return true;
        }
        return false;
    }
    bool meets(Vec from, Vec to, float radius, Contact& c) override {
        for (const doom::Foe& f : enemies) {
            const Vec d = to - from;
            const float t = std::clamp(dot(f.centre - from, d) / std::max(dot(d, d), 1e-6f), 0.0f, 1.0f);
            if (length(from + d * t - f.centre) < f.radius + radius) return c = {from + d * t, f.target.slot, {0, 0, 1}}, true;
        }
        if (wall(from, to, c)) return true;
        if (!solid(to - Vec{0, 0, radius + 0.001f})) return false;
        c = {to, -1, {0, 0, 1}};
        return true;
    }
    bool clear(Vec from, Vec to, Target) override {
        Contact c;
        return !wall(from, to, c);
    }
    const std::vector<doom::Foe>& foes() override { return enemies; }
    bool follow(Target t, Vec& aim) override {
        for (const doom::Foe& f : enemies) {
            if (f.target.slot == t.slot) return aim = f.aim, true;
        }
        return false;
    }
    bool hazard(Vec) override { return lava; }
    bool in_view(Vec) override { return seen; }
    void hurt(Vec at, float reach, int direct, float damage, Vec way) override {
        CHECK(std::fabs(length(way) - 1.0f) < 1e-3f);
        hurts.push_back({at, reach, damage, direct});
    }
    void blast(Vec at, float reach, float damage) override { blasts.push_back({at, reach, damage, -1}); }
    void noise(doom::Noise n, Vec) override { noises.push_back(n); }

    void enemy(int slot, Vec at) { enemies.push_back({{slot, 7}, at, at + Vec{0, 0, 0.8f}, 0.8f, at + Vec{0, 0, 0.8f}}); }
    int count(doom::Noise n) const { return static_cast<int>(std::count(noises.begin(), noises.end(), n)); }
};

constexpr doom::Master kHero = {{500, 500, 100}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}};

void run(doom::Agents& agents, std::size_t level, FakeField& field, int ticks, const std::function<void()>& each = [] {}, doom::Master hero = kHero) {
    for (int i = 0; i < ticks; ++i) {
        agents.step(level, doom::kRac3Balance, hero, field);
        each();
    }
}

// Throws one and runs until it opens.
void open_pod(doom::Agents& agents, std::size_t level, FakeField& field) {
    agents.throw_pod(kHero.at + Vec{0.5f, 0, 1}, {0.05f, 0, 0.03f});
    bool opened = false;
    run(agents, level, field, 200, [&] {
        opened = opened || std::any_of(agents.events().begin(), agents.events().end(), [](const doom::AgentEvent& e) { return e.kind == doom::AgentEvent::Kind::PodOpens; });
    });
    CHECK(opened && agents.pods().empty());
}

void pods(bool pal) {
    FakeField field;
    doom::Agents agents(doom::Pace{pal}, g_parts);
    agents.throw_pod(kHero.at + Vec{0.5f, 0, 1}, {0.1f, 0, 0.06f});
    CHECK(agents.pods().size() == 1 && agents.out() == 0);
    int ticks = 0;
    while (!agents.pods().empty() && ticks < 400) {
        const doom::Pod& p = agents.pods().front();
        CHECK(std::fabs(dot(p.x, p.y)) < 1e-3f && std::fabs(length(p.z) - 1.0f) < 1e-3f);
        run(agents, 0, field, 1);
        ++ticks;
    }
    CHECK(ticks > 20 && ticks < 120 && agents.out() == 4 && field.count(doom::Noise::Spawn) == 4);
    // Four more, and no more than eight.
    agents.throw_pod(kHero.at + Vec{0.5f, 0, 1}, {0.1f, 0, 0.06f});
    agents.throw_pod(kHero.at + Vec{0.5f, 0, 1}, {0.1f, 0, 0.06f});
    run(agents, 0, field, 150);
    CHECK(agents.out() == 8);
    // Into a liquid it just goes.
    FakeField water;
    water.lava = true;
    doom::Agents sunk(doom::Pace{pal}, g_parts);
    sunk.throw_pod(kHero.at + Vec{0.5f, 0, 1}, {0.1f, 0, 0.06f});
    run(sunk, 0, water, 150);
    CHECK(sunk.pods().empty() && sunk.out() == 0);
    agents.clear();
    CHECK(agents.out() == 0 && agents.pods().empty());
}

// With nobody around they stay near the hero, follow him and go out at their time.
void follows(bool pal) {
    FakeField field;
    doom::Agents agents(doom::Pace{pal}, g_parts);
    open_pod(agents, 0, field);
    CHECK(agents.out() == 4);
    bool idled = false, wandered = false;
    run(agents, 0, field, 900, [&] {
        for (const doom::Agent& a : agents.agents()) {
            idled = idled || a.doing == Doing::Idles, wandered = wandered || a.doing == Doing::Wanders;
            CHECK(std::fabs(a.body.at.z - 100.0f) < 0.05f && length(a.body.at - kHero.at) < 9.0f);
        }
    });
    CHECK(idled && wandered && agents.out() == 4 && field.hurts.empty() && field.count(doom::Noise::Step) > 0);
    // He goes off at a run: they come after him.
    doom::Master hero = kHero;
    float farthest = 0.0f;
    for (int i = 0; i < 300; ++i) {
        hero.at.x = 500.0f + 0.1f * static_cast<float>(i);
        agents.step(0, doom::kRac3Balance, hero, field);
        for (const doom::Agent& a : agents.agents()) farthest = std::max(farthest, length(a.body.at - hero.at));
    }
    CHECK(agents.out() == 4 && farthest < 32.0f);
    for (const doom::Agent& a : agents.agents()) CHECK(length(a.body.at - hero.at) < 16.0f);
    for (int i = 0; i < 1300; ++i) agents.step(0, doom::kRac3Balance, hero, field);
    CHECK(agents.out() == 0 && field.hurts.empty());
}

// Each goes after an enemy of its own, if there is one for it, and blows up by it.
void attacks(bool pal, std::size_t level) {
    FakeField field;
    doom::Agents agents(doom::Pace{pal}, g_parts);
    open_pod(agents, level, field);
    field.enemy(3, {512, 503, 100}), field.enemy(4, {488, 496, 100});
    bool angry = false;
    std::vector<int> targets;
    run(agents, level, field, 30, [&] {
        for (const doom::Agent& a : agents.agents()) {
            if (a.angry()) angry = true, targets.push_back(a.target.slot);
        }
    });
    CHECK(angry && std::count(targets.begin(), targets.end(), 3) > 0 && std::count(targets.begin(), targets.end(), 4) > 0);
    run(agents, level, field, pal ? 250 : 300);
    const float full = doom::kRac3Balance.damage[level];
    int blows = 0;
    for (const FakeField::Hurt& h : field.hurts) {
        if (h.reach != 2.0f) continue;
        CHECK(h.damage == full);
        const float near = std::min(length(h.at - field.enemies[0].place), length(h.at - field.enemies[1].place));
        CHECK(near < 4.0f);
        ++blows;
    }
    CHECK(blows == 4 && agents.out() == 0);
    if (level == 0) {
        CHECK(field.count(doom::Noise::Bullet) == 0);
    }
}

// A wall between them and their enemy is walked around, and a gap leapt over.
void ground(bool pal) {
    FakeField field;
    doom::Agents agents(doom::Pace{pal}, g_parts);
    open_pod(agents, 0, field);
    field.boxes.push_back({504, 496, 505, 504});
    field.enemy(3, {510, 500, 100});
    bool inside = false;
    run(agents, 0, field, pal ? 340 : 400, [&] {
        for (const doom::Agent& a : agents.agents()) inside = inside || (a.body.at.x > 504.0f && a.body.at.x < 505.0f && std::fabs(a.body.at.y - 500) < 4.0f);
    });
    CHECK(!inside && !field.hurts.empty());
    for (const FakeField::Hurt& h : field.hurts) CHECK(length(h.at - Vec{510, 500, 100}) < 3.5f);

    for (const float other : {100.0f, 99.0f, 101.5f}) {
        FakeField gap;
        gap.height = [other](float x, float) { return x < 506 ? 100.0f : x < 512 ? 80.0f : other; };
        doom::Agents leaps(doom::Pace{pal}, g_parts);
        open_pod(leaps, 0, gap);
        gap.enemy(3, {520, 500, other});
        bool leapt = false;
        run(leaps, 0, gap, 400, [&] {
            for (const doom::Agent& a : leaps.agents()) {
                leapt = leapt || a.doing == Doing::Leaps;
                CHECK(a.body.at.z > 95.0f);
            }
        });
        CHECK(leapt && !gap.hurts.empty() && gap.hurts.front().at.x > 515.0f);
    }
    // Steps are climbed and ledges of a unit gone down.
    FakeField stairs;
    doom::Agents climbs(doom::Pace{pal}, g_parts);
    open_pod(climbs, 0, stairs);
    stairs.height = [](float x, float) { return 100.0f + 0.5f * std::floor(std::clamp((x - 503.0f) * 0.5f, 0.0f, 3.0f)); };
    stairs.enemy(3, {522, 500, 101.5f});
    run(climbs, 0, stairs, 300);
    CHECK(!stairs.hurts.empty() && stairs.hurts.front().at.z > 101.4f);
}

void guns(bool pal) {
    for (const std::size_t level : {std::size_t{1}, std::size_t{2}}) {
        FakeField field;
        doom::Agents agents(doom::Pace{pal}, g_parts);
        open_pod(agents, level, field);
        // Out of its reach on foot: 30 units of it are not seen at this height, but the gun's 25 are.
        field.enemy(3, {515, 500, 106});
        int shots = 0;
        run(agents, level, field, pal ? 50 : 60, [&] { shots = field.count(doom::Noise::Bullet); });
        const int each = level == 1 ? 2 : 4;
        CHECK(shots >= 4 * each && shots <= 4 * (each + 1));
        run(agents, level, field, 60);
        const auto hit = std::find_if(field.hurts.begin(), field.hurts.end(), [](const FakeField::Hurt& h) { return h.direct == 3; });
        CHECK(hit != field.hurts.end() && std::fabs(hit->damage - doom::kRac3Balance.damage[level] * 0.03f) < 1e-5f && hit->reach == 1.0f);
        // 50 rounds each.
        run(agents, level, field, 1700);
        CHECK(field.count(doom::Noise::Bullet) <= 200);
    }
}

// V4 and V5 hover beside the hero, shoot until their rounds are gone, come down and blow up.
void hovers(bool pal, std::size_t level) {
    FakeField field;
    doom::Agents agents(doom::Pace{pal}, g_parts);
    CHECK(agents.deploy(level, kHero, field) && agents.out() == 4 && agents.shared_ammo() == (level == 3 ? 120 : 40));
    CHECK(!agents.deploy(level, kHero, field));
    const auto places = doom::places_beside(kHero);
    CHECK(places[0].y > kHero.at.y && places[0].z > kHero.at.z && places[3].y < kHero.at.y && places[1].z > places[0].z);
    run(agents, level, field, 200, [&] {
        for (const doom::Agent& a : agents.agents()) CHECK(length(a.body.at - places[static_cast<std::size_t>(a.slot)]) < 0.5f && a.move == doom::Move::Hover);
    });
    for (const doom::Agent& a : agents.agents()) CHECK(a.doing == Doing::Hovers && a.opacity == 128 && std::cos(a.body.heading) > 0.99f);
    // They follow him through the air.
    doom::Master hero = kHero;
    for (int i = 0; i < 200; ++i) {
        hero.at.x += 0.1f;
        agents.step(level, doom::kRac3Balance, hero, field);
    }
    for (const doom::Agent& a : agents.agents()) CHECK(length(a.body.at - hero.at) < 9.0f);
    field.enemy(3, {hero.at.x + 12, 500, 100});
    const doom::Noise shot = level == 3 ? doom::Noise::Bullet : doom::Noise::Rocket;
    bool walks = false;
    std::size_t rockets = 0;
    for (int i = 0; i < 1500 && agents.out() > 0; ++i) {
        agents.step(level, doom::kRac3Balance, hero, field);
        rockets = std::max(rockets, agents.shots().rockets().size());
        for (const doom::Agent& a : agents.agents()) walks = walks || a.doing == Doing::Chases;
    }
    CHECK(field.count(shot) == (level == 3 ? 120 : 40) && walks && agents.out() == 0);
    const float part = level == 3 ? 0.03f : 0.25f;
    const auto direct = std::count_if(field.hurts.begin(), field.hurts.end(), [&](const FakeField::Hurt& h) {
        return h.direct == 3 && std::fabs(h.damage - doom::kRac3Balance.damage[level] * part) < 1e-4f;
    });
    CHECK(direct > (level == 3 ? 110 : 34));
    if (level == 4) {
        CHECK(rockets > 0 && !field.blasts.empty());
        run(agents, level, field, 80);
        const auto widest = std::max_element(field.blasts.begin(), field.blasts.end(), [](const FakeField::Hurt& a, const FakeField::Hurt& b) { return a.reach < b.reach; });
        CHECK(std::fabs(widest->reach - 8.0f) < 1e-3f && widest->damage == 30.0f && agents.shots().dread() == nullptr);
    } else {
        CHECK(field.blasts.empty());
    }
}

// What ends them early: the way to nowhere, lava, and being left behind.
void ends(bool pal) {
    FakeField cliff;
    doom::Agents agents(doom::Pace{pal}, g_parts);
    open_pod(agents, 0, cliff);
    doom::Master hero = kHero;
    hero.at = {515, 500, 130};
    cliff.height = [](float x, float) { return x < 505 ? 100.0f : 50.0f; };
    run(agents, 0, cliff, 200, [] {}, hero);
    CHECK(agents.out() == 0 && cliff.hurts.size() == 4);

    FakeField far;
    doom::Agents left(doom::Pace{pal}, g_parts);
    open_pod(left, 0, far);
    hero.at = {600, 500, 100};
    run(left, 0, far, 70, [] {}, hero);
    CHECK(left.out() == 0 && far.hurts.size() == 4);

    FakeField lava;
    doom::Agents burns(doom::Pace{pal}, g_parts);
    open_pod(burns, 0, lava);
    lava.lava = true;
    run(burns, 0, lava, 70);
    CHECK(burns.out() == 0);
}

// All of it drawn: no more quads than there is room for, and none with a place that is no number.
struct Counter final : rac3::Particles {
    int all = 0;
    void add(const rac3::Ember&) override { ++all; }
    void add(const rac3::Fade&) override { ++all; }
    void add(const rac3::Flame&) override { ++all; }
    void add(const rac3::Flare&) override { ++all; }
    void add(const rac3::Streak&) override { ++all; }
    void add(const rac3::Dome&) override { ++all; }
    void add(const rac3::Glint&) override { ++all; }
    void add(const rac3::Puff&) override { ++all; }
};

void drawn(bool pal, std::size_t level) {
    FakeField field;
    doom::Agents agents(doom::Pace{pal}, g_parts);
    doom::Looks looks(doom::Pace{pal});
    Counter particles;
    rac3::Blasts blasts(particles);
    if (level >= 3) agents.deploy(level, kHero, field);
    agents.throw_pod(kHero.at + Vec{0.5f, 0, 1}, {0.1f, 0, 0.06f});
    std::size_t most = 0;
    const doom::Looks::Ground below = [](Vec from, float, Vec& at, Vec& normal) { return at = {from.x, from.y, 100}, normal = {0, 0, 1}, true; };
    for (int i = 0; i < 1200; ++i) {
        if (i == 200) field.enemy(3, {510, 500, 100}), field.enemy(4, {510, 508, 100});
        agents.step(level, doom::kRac3Balance, kHero, field);
        looks.start({{490, 500, 103}, unit(Vec{1, 0, -0.2f}), {0, 0, 1}});
        looks.agents(agents, below, blasts, particles);
        looks.landing({505, 500, 100}, {0, 0, 1}, i % 2 == 0);
        looks.finish();
        most = std::max(most, looks.quads().size());
        CHECK(looks.quads().size() <= doom::kMostQuads);
        for (const rac3::Quad& q : looks.quads()) {
            for (const rac3::Quad::Corner& c : q.corners) CHECK(std::isfinite(length(c.at)) && length(c.at - kHero.at) < 200.0f);
            CHECK(q.picture >= 0 && q.picture < static_cast<int>(doom::kArts));
        }
    }
    CHECK(most > 20);
    std::printf("V%zu: at most %zu quads, %d particles\n", level + 1, most, particles.all);
}

}  // namespace

int main() {
    for (const bool pal : {false, true}) {
        pods(pal);
        follows(pal);
        attacks(pal, 0), attacks(pal, 1), attacks(pal, 2);
        ground(pal);
        guns(pal);
        hovers(pal, 3), hovers(pal, 4);
        ends(pal);
        for (std::size_t level = 0; level < doom::kLevels; ++level) drawn(pal, level);
    }
    return report();
}
