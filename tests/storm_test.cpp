// SPDX-License-Identifier: GPL-3.0-or-later
// The Spitting Hydra's charge, targets, arcs and bolts, on both kinds of disc, and how they look.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "weapons/spitting_hydra/balance_rac3.hpp"
#include "weapons/spitting_hydra/looks.hpp"
#include "weapons/spitting_hydra/storm.hpp"

using namespace rac3;
using namespace rac3::spitting_hydra;

namespace {

struct Counts final : Particles {
    int embers = 0, puffs = 0, glints = 0;
    void add(const Ember& e) override {
        ++embers;
        CHECK(e.ticks > 0 && std::isfinite(e.velocity.x) && std::isfinite(e.at.x));
    }
    void add(const Puff& p) override {
        ++puffs;
        CHECK(p.smoke);
    }
    void add(const Glint&) override { ++glints; }
    void add(const Fade&) override {}
    void add(const Flame&) override {}
    void add(const Flare&) override {}
    void add(const Streak&) override {}
    void add(const Dome&) override {}
    void add(const Debris&) override {}
};

struct Foe {
    Vec at;
    bool crate = false, alive = true;
    std::vector<float> hits = {};
    int hit_at = -1;
};

// Everyone is a ball of radius 0.5. There may be a wall across, at an x. Of the hits in one tick the strongest counts,
// as in the game.
struct Yard final : Field {
    std::vector<Foe> foes;
    float wall_at = 1e9f;
    int ammo = 15, now = 0;
    int noises[static_cast<std::size_t>(Noise::Count)] = {};

    static Target name(std::size_t i) { return {static_cast<int>(i), 7}; }
    int heard(Noise n) const { return noises[static_cast<std::size_t>(n)]; }
    std::vector<Candidate> seen(bool crates) const {
        std::vector<Candidate> all;
        for (std::size_t i = 0; i < foes.size(); ++i) {
            if (!foes[i].alive || (foes[i].crate && !crates)) continue;
            Candidate c;
            c.target = name(i), c.aim = foes[i].at, c.breakable = foes[i].crate;
            all.push_back(c);
        }
        return all;
    }
    std::vector<Candidate> ahead(Vec from, Vec aim) override {
        return pick_targets(from, aim, kHoldCone, seen(false), kMostSeen, [](const Candidate&) { return true; });
    }
    bool near(Vec from, Vec aim, Candidate& found) override {
        const auto all = pick_targets(from, aim, kBoltCone, seen(true), 1, [](const Candidate&) { return true; });
        if (!all.empty()) found = all.front();
        return !all.empty();
    }
    bool holds(Target t, Vec& at) override { return aim(t, at); }
    bool aim(Target t, Vec& at) override {
        const Foe& f = foes.at(static_cast<std::size_t>(t.slot));
        at = f.at;
        return f.alive;
    }
    bool wall(Vec from, Vec to, Vec& point) override {
        if ((from.x < wall_at) == (to.x < wall_at)) return false;
        point = from + (to - from) * ((wall_at - from.x) / (to.x - from.x));
        return true;
    }
    bool shot(Vec from, Vec to, Contact& c) override {
        const Vec way = to - from;
        float best = 2.0f;
        for (std::size_t i = 0; i < foes.size(); ++i) {
            const float part = std::clamp(dot(foes[i].at - from, way) / dot(way, way), 0.0f, 1.0f);
            if (!foes[i].alive || part >= best || length(from + way * part - foes[i].at) > 0.5f) continue;
            best = part, c = {from + way * part, static_cast<int>(i), from - to};
        }
        Vec point;
        if (wall(from, to, point) && length(point - from) < best * length(way)) best = 0.0f, c = {point, -1, {-1, 0, 0}};
        return best <= 1.0f;
    }
    std::vector<Body> bodies() override {
        std::vector<Body> all;
        for (std::size_t i = 0; i < foes.size(); ++i) {
            if (!foes[i].alive) continue;
            Body b;
            b.slot = static_cast<int>(i), b.centre = foes[i].at, b.radius = 0.5f, b.enemy = !foes[i].crate, b.breakable = foes[i].crate;
            all.push_back(b);
        }
        return all;
    }
    std::uint32_t identity(int) override { return 7; }
    void hurt(const Body& victim, float damage, Vec from, Vec way) override {
        CHECK(std::isfinite(from.x) && std::isfinite(way.x) && damage > 0.0f);
        Foe& f = foes.at(static_cast<std::size_t>(victim.slot));
        if (f.hit_at == now) {
            f.hits.back() = std::max(f.hits.back(), damage);
        } else {
            f.hits.push_back(damage);
        }
        f.hit_at = now;
    }
    bool spend() override { return ammo > 0 && ammo-- > 0; }
    void noise(Noise n) override { ++noises[static_cast<std::size_t>(n)]; }
};

constexpr Vec kHero = {500, 500, 100}, kUp = {0, 0, 1};
const Stance kStance = {{501, 500, 101}, {500.2f, 500, 101}, {500.1f, 500, 101}, {1, 0, 0}, kUp, kHero, {494, 500, 103}, false};
const Eye kEye = {{494, 500, 103}, {1, 0, 0}, kUp};

struct Run {
    Run(bool pal, std::size_t l) : storm(pal), looks(pal), level(l) {}
    Yard yard;
    Storm storm;
    Counts particles;
    Looks looks;
    std::array<int, kArts> drawn{};
    std::size_t level, most_quads = 0;
    bool was = false;
    Stance stance = kStance;

    void tick(bool held, bool may = true) {
        ++yard.now;
        storm.tick({held, held && !was, may, yard.ammo, level}, stance, kRac3Balance, yard, particles);
        was = held;
        storm.step(level, kHero, kUp, kRac3Balance, yard, particles);
        looks.tick(storm, true, kEye);
        most_quads = std::max(most_quads, looks.quads().size());
        for (const Quad& q : looks.quads()) {
            CHECK(q.picture >= 0 && q.picture < static_cast<int>(kArts));
            ++drawn[static_cast<std::size_t>(q.picture)];
            for (const Quad::Corner& c : q.corners) CHECK(std::isfinite(c.at.x) && std::isfinite(c.at.y) && std::isfinite(c.at.z));
        }
    }
    void ticks(int n, bool held) {
        for (int i = 0; i < n; ++i) tick(held);
    }
};

// Nine enemies in a row across, `far` ahead.
void line_up(Yard& yard, float far) {
    for (int i = 0; i < 9; ++i) yard.foes.push_back({{501 + far, 500 + 1.2f * static_cast<float>(i - 4), 101}});
}

void check_holding(bool pal) {
    constexpr std::size_t arcs[] = {3, 4, 5, 6, 7};
    constexpr int every[] = {15, 15, 12, 12, 10}, lasts[] = {30, 30, 35, 35, 40};
    for (std::size_t level = 0; level < kLevels; ++level) {
        Run r(pal, level);
        line_up(r.yard, 20.0f);
        r.ticks(every[level] - 1, true);
        CHECK(r.storm.held() == 0 && r.storm.charging());
        r.tick(true);
        CHECK(r.storm.held() == 1 && r.storm.marks().size() == 1 && r.yard.heard(Noise::Take) == 1);
        r.ticks(every[level] * static_cast<int>(arcs[level] - 1) - 1, true);
        CHECK(r.storm.held() == arcs[level] - 1 && !r.storm.full());
        r.tick(true);
        CHECK(r.storm.held() == arcs[level] && r.storm.full());
        r.ticks(200, true);  // no more than that, and it waits
        CHECK(r.storm.held() == arcs[level] && r.storm.charge() == kFullCharge && r.yard.ammo == 15);

        // Let go: a round, and each it holds is struck once, for the whole damage.
        r.tick(false);
        CHECK(r.storm.fired() && r.yard.ammo == 14 && r.yard.heard(Noise::Shot) == 1 && r.storm.arcs().size() == arcs[level]);
        int ticks = 1;
        for (; r.storm.firing() && ticks < 100; ++ticks) r.tick(false);
        CHECK(ticks == lasts[level] && !r.storm.fired() && r.storm.held() == 0 && r.storm.charge() == 0);
        CHECK(r.most_quads > 100 && r.particles.puffs >= 20);
        for (const Art art : {Art::Ray, Art::Cloud, Art::Disc}) CHECK(r.drawn[static_cast<std::size_t>(art)] > 0);
        std::size_t struck = 0;
        for (const Foe& f : r.yard.foes) {
            CHECK(f.hits.size() <= 1 && (f.hits.empty() || f.hits[0] == kRac3Balance.damage[level]));
            struck += f.hits.size();
        }
        CHECK(struck >= arcs[level]);
        r.ticks(60, false);
        CHECK(r.storm.bolts().empty());
    }
}

void check_short(bool pal) {
    Run r(pal, 0);
    line_up(r.yard, 20.0f);
    r.ticks(kReady - 1, true);
    r.tick(false);
    CHECK(!r.storm.firing() && r.yard.ammo == 15 && r.yard.heard(Noise::Fizzle) == 1 && r.storm.held() == 0);
    r.ticks(kReady, true);
    r.tick(false);
    CHECK(r.storm.firing() && r.yard.ammo == 14);
    // It does not charge during a shot, and does right after.
    r.ticks(29, true);
    CHECK(!r.storm.firing() && !r.storm.charging());
    r.tick(true);
    CHECK(r.storm.charging() && r.storm.charge() == 1);

    // Out of his hand it forgets, and nothing is fired.
    r.ticks(40, true);
    r.storm.put_away();
    CHECK(r.storm.held() == 0 && r.storm.charge() == 0 && r.storm.glow() == 0.0f);
    r.tick(false);
    CHECK(r.yard.ammo == 14);

    // No charging where guns do not fire. The empty click comes once a press.
    r.was = false;
    for (int i = 0; i < 40; ++i) r.tick(true, false);
    CHECK(r.storm.charge() == 0);
    r.tick(false);
    r.yard.ammo = 0;
    r.ticks(40, true);
    CHECK(r.storm.charge() == 0 && r.yard.heard(Noise::Empty) == 1);
}

// Enemies that are near get the bolt too, with half the damage, some ticks before the strike.
void check_bolt(bool pal) {
    for (std::size_t level = 0; level < kLevels; ++level) {
        Run r(pal, level);
        r.yard.foes.push_back({{507, 500, 101}});
        r.ticks(60, true);
        CHECK(r.storm.held() == 1);
        r.ticks(80, false);
        const std::vector<float>& hits = r.yard.foes[0].hits;
        const float whole = kRac3Balance.damage[level];
        CHECK(!hits.empty());
        if (level == 4) {
            CHECK(std::count(hits.begin(), hits.end(), whole) == 1 && std::count(hits.begin(), hits.end(), 3.0f) == 1);
        } else {
            // V1 and V2 strike first and the bolt comes too soon after. At V3 and V4 it is the other way round.
            CHECK(hits.size() == 1 && hits[0] == (level < 2 ? whole : whole * 0.5f));
        }
        CHECK(r.particles.glints > 0);
    }
}

// Nobody ahead: arcs go out all the same, and up to a wall. Crates by its foot at V5.
void check_wall(bool pal) {
    Run r(pal, 4);
    r.yard.wall_at = 512.0f;
    r.ticks(40, true);
    CHECK(r.storm.held() == 0);
    r.yard.foes.push_back({{511, 500, 101}, true});
    int cut = 0;
    for (int i = 0; i < 45; ++i) {
        r.tick(false);
        for (const Arc& a : r.storm.arcs()) cut += a.shown > 0 && a.shown + 1 < Arc::kPoints;
    }
    CHECK(cut > 50 && r.particles.puffs > 50 && !r.yard.foes[0].hits.empty());

    // The arcs of its charge feel the level from V3 on.
    for (const std::size_t level : {std::size_t{1}, std::size_t{2}}) {
        Run f(pal, level);
        f.yard.wall_at = 502.0f;
        int touches = 0;
        for (int i = 0; i < 300; ++i) {
            f.tick(true);
            for (const Feeler& x : f.storm.feelers()) touches += x.touches;
        }
        CHECK((touches > 0) == (level == 2));
    }
}

}  // namespace

int main() {
    const Vec start = {1, 2, 3}, end = {9, 8, 7};
    CHECK(length(cubic(start, end, {4, 4, 9}, {12, 1, 2}, 0.0f) - start) < 1e-5f);
    CHECK(length(cubic(start, end, {4, 4, 9}, {12, 1, 2}, 1.0f) - end) < 1e-5f);
    for (const bool pal : {false, true}) {
        check_holding(pal);
        check_short(pal);
        check_bolt(pal);
        check_wall(pal);
    }
    CHECK(own_pictures().size() == kArts);
    for (const EffectPicture& p : own_pictures()) CHECK(p.valid());
    return report();
}
