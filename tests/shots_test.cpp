// SPDX-License-Identifier: GPL-3.0-or-later
// The Annihilator's rockets, mines and small rockets in flight, at both games' tick rates, and their effects.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "shared/damage.hpp"
#include "weapons/annihilator/balance_rac3.hpp"
#include "weapons/annihilator/effects.hpp"
#include "weapons/annihilator/shots.hpp"

using namespace rac3;
using namespace rac3::annihilator;

namespace {

bool close(float a, float b, float slack) { return std::fabs(a - b) <= slack; }

struct Foe {
    Vec at;
    float health = 1000.0f;
    bool breakable = false;
    bool drawn = true;
    int hits = 0;
};

struct Hurt {
    int slot;
    std::uint32_t mask;
    float damage;
    Vec push;
};

// A floor and a wall at `far`. Everyone is a ball of radius 0.5.
struct Yard final : Field {
    float far = 1e9f, floor = 100.0f;
    std::vector<Foe> foes;
    std::vector<Hurt> hurts;
    int bounces = 0, rockets = 0, mines = 0, seekers = 0, glows = 0;

    static Target name(std::size_t i) { return {static_cast<int>(i), 7}; }
    bool shot(Vec from, Vec to, Contact& c) override {
        for (std::size_t i = 0; i < foes.size(); ++i) {
            const Vec way = to - from;
            const float part = std::clamp(dot(foes[i].at - from, way) / dot(way, way), 0.0f, 1.0f);
            if (foes[i].health <= 0.0f || length(from + way * part - foes[i].at) > 0.5f) continue;
            c = {from + way * part, static_cast<int>(i), from - to};
            return true;
        }
        if (!(from.x < far && to.x >= far)) return false;
        c = {from + (to - from) * ((far - from.x) / (to.x - from.x)), -1, {-3, 0, 0}};
        return true;
    }
    bool ground(Vec from, Vec to, Vec& point) override {
        if (!(from.z >= floor && to.z < floor)) return false;
        point = {to.x, to.y, floor};
        return true;
    }
    bool find(Target, Vec&, Vec&) override { return false; }
    std::vector<Near> near(Vec centre, float reach) override {
        std::vector<Near> all;
        for (std::size_t i = 0; i < foes.size(); ++i) {
            const Foe& f = foes[i];
            if (f.health > 0.0f && length(f.at - centre) <= reach + 0.5f) all.push_back({name(i), f.at, f.at, !f.breakable, f.drawn});
        }
        std::sort(all.begin(), all.end(), [&](const Near& a, const Near& b) { return length(a.place - centre) < length(b.place - centre); });
        return all;
    }
    bool follow(Target t, Vec& aim) override {
        const Foe& f = foes[static_cast<std::size_t>(t.slot)];
        aim = f.at;
        return f.health > 0.0f;
    }
    Swept sweep(const Sweep& s) override {
        Swept out;
        out.at = s.to, out.velocity = s.velocity;
        if (s.to.z - s.radius <= floor) {
            out.hit = true, out.normal = {0, 0, 1}, out.surface = 2;
            out.at.z = floor + s.radius + 0.001f;
            out.velocity.z = std::fabs(s.velocity.z) * s.keep;
        }
        for (const Foe& f : foes) {
            if (s.flags != 0 && f.health > 0.0f && length(f.at - s.to) < 0.5f + s.radius) out.hit = true, out.normal = unit(s.to - f.at);
        }
        return out;
    }
    void hit(int slot, std::uint32_t mask, float damage, Vec, Vec push) override {
        hurts.push_back({slot, mask, damage, push});
        Foe& f = foes[static_cast<std::size_t>(slot)];
        f.health -= damage, ++f.hits;
    }
    void flew(const Rocket&) override { ++glows; }
    void burst(const Rocket&, const Contact&) override { ++rockets; }
    void bounced(const Mine&) override { ++bounces; }
    void burst(const Mine&) override { ++mines; }
    void flew(const Seeker&, float) override {}
    void burst(const Seeker&) override { ++seekers; }
};

constexpr Vec kHero = {500, 500, 101}, kEye = {495, 500, 104}, kEast = {1, 0, 0};

struct Run {
    explicit Run(float t, std::uint32_t seed = 17) : ticks(t), shots(t, seed) { shots.use(kRac3Balance); }
    void go(float seconds) {
        for (int i = 0, n = static_cast<int>(std::lround(seconds * 60.0f / ticks)); i < n; ++i) shots.tick(kHero, kEye, yard);
    }
    float ticks;
    Shots shots;
    Yard yard;
};

void check_rocket(float t) {
    Run run(t);
    run.shots.fire(0, kHero, {2, 0, 0});
    run.go(0.5f);
    CHECK(run.shots.rockets().size() == 1 && close(run.shots.rockets()[0].at.x, 530.0f, 0.01f));
    CHECK(close(run.shots.rockets()[0].tail().x, 529.6f, 0.01f));
    run.go(0.8f);  // 75 units and no further, with no blast
    CHECK(run.shots.rockets().empty() && run.yard.rockets == 0);

    // It hurts what it meets and splashes all that is close, itself too, as in RAC3.
    run.yard.foes = {{{510, 500, 101}}, {{510, 501, 101}}, {{510, 504, 101}}};
    run.shots.fire(0, kHero, kEast);
    run.go(0.5f);
    CHECK(run.yard.rockets == 1 && run.shots.rockets().empty() && run.yard.hurts.size() == 3);
    CHECK(run.yard.hurts[0].slot == 0 && run.yard.hurts[0].damage == 25.0f && run.yard.hurts[0].mask == kDirectHit);
    CHECK(run.yard.hurts[1].damage == 6.0f && run.yard.hurts[1].mask == kSplashHit && run.yard.foes[2].hits == 0);
    CHECK(run.shots.mines().empty() && run.shots.seekers().empty());

    // It keeps off the ground.
    run.yard.foes.clear();
    run.shots.fire(0, {500, 500, 100.1f}, kEast);
    run.go(0.2f);
    CHECK(run.shots.rockets().size() == 1 && close(run.shots.rockets()[0].at.z, 100.25f, 1e-3f));
    run.shots.clear();
    CHECK(run.shots.rockets().empty());
}

void check_mines(float t) {
    for (const std::size_t level : {1u, 2u, 3u}) {
        Run run(t);
        run.yard.far = 510.0f;
        run.shots.fire(level, kHero, kEast);
        run.go(0.3f);
        const std::size_t count = level == 1 ? 4 : 6;
        CHECK(run.yard.rockets == 1 && run.shots.mines().size() == count && run.shots.mines()[0].heavy == (level == 3));
        // They go off by themselves after 4 to 6 seconds, and hurt nobody then.
        run.go(3.5f);
        CHECK(run.shots.mines().size() == count && run.yard.bounces > 0);
        for (const Mine& m : run.shots.mines()) CHECK(m.at.z >= 100.0f && m.at.z < 110.0f && close(length(m.axes[0]), 1.0f, 1e-3f));
        run.go(3.0f);
        CHECK(run.shots.mines().empty() && run.yard.mines == static_cast<int>(count) && run.yard.hurts.empty());
    }
    // One that is armed goes to an enemy and hurts it, alone, for a tenth.
    Run run(t);
    run.yard.foes = {{{503, 500, 100.5f}}, {{503, 501, 100.5f}}};
    run.shots.throw_mine(1, {500, 500, 101}, {0, 1, 1}, 0);
    run.go(1.0f);
    CHECK(run.yard.hurts.empty() && run.shots.mines().size() == 1);
    run.go(3.0f);
    CHECK(run.yard.hurts.size() == 1 && run.shots.mines().empty() && close(run.yard.hurts[0].damage, 3.0f, 1e-4f));
    // The one it goes for must be in the picture.
    Run unseen(t);
    unseen.yard.foes = {{{506, 500, 100.5f}, 1000.0f, false, false}};
    unseen.shots.throw_mine(1, {500, 500, 101}, {0, 1, 1}, 0);
    unseen.go(1.0f);
    CHECK(unseen.shots.mines()[0].at.x == 500.0f);
    // Never more than there are props for.
    for (int i = 0; i < 100; ++i) run.shots.throw_mine(3, kHero, {0, 0, 5}, i);
    CHECK(run.shots.mines().size() == Shots::kMostMines);
}

void check_seekers(float t) {
    int sent = 0, met = 0;
    for (std::uint32_t seed = 1; seed <= 8; ++seed) {
        Run run(t, seed);
        run.yard.far = 510.0f;
        for (int i = 0; i < 4; ++i) run.yard.foes.push_back({{501.0f + static_cast<float>(i), 506.0f, 101.0f}});
        run.shots.fire(4, kHero, kEast);
        run.go(0.3f);
        CHECK(run.shots.seekers().size() == 7);
        // Each enemy has at least one after it, and none many more than another.
        std::vector<int> after;
        for (const Seeker& s : run.shots.seekers()) {
            CHECK(close(length(s.velocity), std::min(length(s.velocity), s.most), 1e-3f));
            if (s.target) after.push_back(s.target.slot);
        }
        std::sort(after.begin(), after.end());
        for (int i = 0; i < 4; ++i) CHECK(std::count(after.begin(), after.end(), i) <= 3);
        CHECK(after.size() >= 6);
        run.go(5.5f);
        CHECK(run.shots.seekers().empty());
        sent += 7;
        for (const Hurt& h : run.yard.hurts) CHECK(close(h.damage, 14.0f, 1e-4f) && h.mask == kSplashHit);
        for (const Foe& f : run.yard.foes) met += f.hits > 0;
    }
    std::printf("%d small rockets hit %d of 32 enemies\n", sent, met);
    CHECK(met >= 12);
}

// One enemy, met by the rocket itself, or a way off from the wall it hits: all of them go for it.
void check_one_enemy(float t) {
    for (const Vec foe : {Vec{509, 500, 101}, Vec{504, 508, 101}, Vec{492, 512, 101}}) {
        int hits = 0;
        for (std::uint32_t seed = 1; seed <= 8; ++seed) {
            Run run(t, seed);
            run.yard.far = 510.0f;
            run.yard.foes = {{foe, 10000.0f}};
            run.shots.fire(4, kHero, kEast);
            run.go(0.3f);
            const auto before = run.yard.foes[0].hits;
            run.go(5.5f);
            hits += run.yard.foes[0].hits - before;
        }
        std::printf("one enemy at %.0f %.0f: %d of 56 hit it\n", foe.x, foe.y, hits);
        CHECK(hits >= 28);  // the others meet the ground beside it
    }
}

// Keeps count, and notes when each flare came.
struct Counting final : Particles {
    std::size_t count = 0, flares = 0;
    void add(const Ember& e) override {
        ++count;
        CHECK(e.ticks > 0 && std::isfinite(e.at.x));
    }
    void add(const Fade&) override { ++count; }
    void add(const Flame&) override { ++count; }
    void add(const Flare&) override { ++count, ++flares; }
    void add(const Streak&) override { ++count; }
    void add(const Spark&) override { ++count; }
    void add(const Dome&) override { ++count; }
    void add(const Glint&) override { ++count; }
    void add(const Puff&) override { ++count; }
    void add(const Glare&) override { ++count; }
    void add(const Rising&) override { ++count; }
    void add(const Debris&) override { ++count; }
};

void check_effects() {
    std::size_t made[kLevels] = {};
    for (std::size_t level = 0; level < kLevels; ++level) {
        Counting particles;
        Effects effects(particles);
        Rocket r;
        r.at = {510, 500, 101}, r.before = {509, 500, 101}, r.way = kEast, r.level = level;
        effects.burst(r, {{510, 500, 101}, -1, {-1, 0, 0}}, kEye);
        for (int i = 0; i < 90; ++i) effects.tick(kEye);
        made[level] = particles.count;
        for (int i = 0; i < 90; ++i) effects.tick(kEye);
        CHECK(particles.count == made[level] && made[level] > 0 && effects.flash() == 0.0f);
        particles.count = 0;
        effects.flew(r);
        CHECK(particles.count == 6);  // one puff every 0.15
    }
    CHECK(made[2] > made[0]);

    // Two of V2's flares wait: none of theirs in the first tick, both in the second.
    Counting late, plain;
    Effects a(late), b(plain);
    Rocket r;
    r.way = kEast, r.level = 1;
    a.burst(r, {{}, -1, {0, 0, 1}}, kEye);
    r.level = 0;
    b.burst(r, {{}, -1, {0, 0, 1}}, kEye);
    a.tick(kEye), b.tick(kEye);
    const std::size_t first = late.flares - plain.flares;
    a.tick(kEye), b.tick(kEye);
    CHECK(late.flares - plain.flares == first + 2);

    // The gun smokes for six ticks after a shot.
    Counting smoke;
    Effects gun(smoke);
    gun.muzzle_smoke({}, {1, 0, 0}, {0, 1, 0});
    CHECK(smoke.count == 0);
    gun.muzzle({}, kEast, {});
    CHECK(smoke.count == 40);
    for (int i = 0; i < 10; ++i) gun.muzzle_smoke({}, {1, 0, 0}, {0, 1, 0});
    CHECK(smoke.count == 40 + 6 * 7);
}

}  // namespace

int main() {
    for (const float ticks : {1.0f, 1.2f}) {
        check_rocket(ticks);
        check_mines(ticks);
        check_seekers(ticks);
        check_one_enemy(ticks);
    }
    check_effects();
    return report();
}
