// SPDX-License-Identifier: GPL-3.0-or-later
// The Nitro Launcher's charges, blasts, clouds and small shots, at both games' tick rates, and how they look.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

#include "weapons/nitro_launcher/balance_rac3.hpp"
#include "weapons/nitro_launcher/charges.hpp"
#include "weapons/nitro_launcher/effects.hpp"
#include "weapons/nitro_launcher/looks.hpp"
#include "weapons/nitro_launcher/nitro_launcher.hpp"

using namespace rac3;
using namespace rac3::nitro_launcher;

namespace {

struct Foe {
    Vec at;
    float health = 1000.0f;
    bool breakable = false;
    int hits = 0;
};
struct Hurt {
    int slot;
    std::uint32_t mask;
    float damage;
};

struct Counts final : Particles {
    int embers = 0, fades = 0, flames = 0, flares = 0, sparks = 0, glints = 0, debris = 0, others = 0;
    void add(const Ember& e) override {
        ++embers;
        CHECK(e.ticks > 0);
    }
    void add(const Fade&) override { ++fades; }
    void add(const Flame& f) override {
        ++flames;
        CHECK(f.ticks > 0 && std::isfinite(f.velocity.x));
    }
    void add(const Flare&) override { ++flares; }
    void add(const rac3::Streak&) override { ++others; }
    void add(const rac3::Spark& s) override {
        ++sparks;
        CHECK(s.trail);
    }
    void add(const Dome&) override { ++others; }
    void add(const Glint&) override { ++glints; }
    void add(const Debris&) override { ++debris; }
};

// A floor at 100. Everyone is a ball of radius 0.5.
struct Yard final : Field {
    std::vector<Foe> foes;
    std::vector<Hurt> hurts;
    Counts particles;
    Effects effects{particles};
    Looks looks;
    int went = 0, flashes = 0, bursts = 0, burns = 0, bolts = 0, small = 0;
    Vec last_blast;

    static Target name(std::size_t i) { return {static_cast<int>(i), 7}; }
    bool shot(Vec from, Vec to, Contact& c) override {
        for (std::size_t i = 0; i < foes.size(); ++i) {
            const Vec way = to - from;
            const float part = std::clamp(dot(foes[i].at - from, way) / std::max(dot(way, way), 1e-9f), 0.0f, 1.0f);
            if (foes[i].health <= 0.0f || length(from + way * part - foes[i].at) > 0.5f) continue;
            c = {from + way * part, static_cast<int>(i), from - to};
            return true;
        }
        if (from.z < 100.0f || to.z >= 100.0f) return false;
        const float part = (from.z - 100.0f) / (from.z - to.z);
        c = {from + (to - from) * part, -1, {0, 0, 3}};
        return true;
    }
    bool ground(Vec, Vec, Vec&) override { return false; }
    bool find(Target, Vec&, Vec&) override { return false; }
    std::vector<Near> near(Vec centre, float reach) override {
        std::vector<Near> all;
        for (std::size_t i = 0; i < foes.size(); ++i) {
            const Foe& f = foes[i];
            if (f.health > 0.0f && length(f.at - centre) <= reach + 0.5f) all.push_back({name(i), f.at, f.at, !f.breakable});
        }
        std::sort(all.begin(), all.end(), [&](const Near& a, const Near& b) { return length(a.place - centre) < length(b.place - centre); });
        return all;
    }
    bool breakable(int slot) override { return foes[static_cast<std::size_t>(slot)].breakable; }
    void hit(int slot, std::uint32_t mask, float damage, Vec, Vec push) override {
        CHECK(std::isfinite(push.x));
        hurts.push_back({slot, mask, damage});
        Foe& f = foes[static_cast<std::size_t>(slot)];
        f.health -= damage, ++f.hits;
    }
    void went_off(const nitro_launcher::Blast& b) override { ++went, last_blast = b.at; }
    void flashed(const nitro_launcher::Blast& b) override { ++flashes, effects.flashed(b); }
    void burst(const nitro_launcher::Blast& b) override { ++bursts, effects.burst(b, kEye), looks.burst(b, kEye); }
    void burned(const nitro_launcher::Blast& b) override { ++burns, effects.burned(b), looks.burned(b); }
    void struck(const Cloud& c, Vec to) override { ++bolts, looks.struck(c, to); }
    void flew(const Fragment& f) override { effects.flew(f); }
    void burst(const Fragment& f) override { ++small, effects.burst(f, kEye); }

    static constexpr Vec kEye = {490, 500, 104};
};
constexpr Vec Yard::kEye;
constexpr Vec kHero = {500, 500, 101}, kGun = {500, 500, 101};

struct Run {
    explicit Run(float t) : steps(t), each(t) {
        charges.use(kRac3Balance);
        yard.looks.use(own_pictures());
    }
    // One game tick, drawn too.
    void tick() {
        for (int n = steps.next(); n > 0; --n) charges.step(kHero, yard), yard.looks.step(), ++taken;
        yard.effects.tick(Yard::kEye);
        Eye eye;
        eye.at = Yard::kEye, eye.forward = {1, 0, 0}, eye.up = {0, 0, 1}, eye.hero = kHero;
        yard.looks.begin(eye, [](Vec at) { return Uv{0.5f + (at.y - 500.0f) * 0.01f, 0.5f - (at.z - 104.0f) * 0.01f}; });
        yard.looks.draw(charges, steps.ahead());
        most = std::max(most, yard.looks.quads().size());
        for (const Quad& q : yard.looks.quads()) {
            CHECK(q.picture < static_cast<int>(kArts));
            for (const Quad::Corner& c : q.corners) {
                CHECK(std::isfinite(c.at.x) && std::isfinite(c.at.y) && std::isfinite(c.at.z) && std::isfinite(c.uv.u) && std::isfinite(c.uv.v));
            }
        }
    }
    void go(float seconds) {
        for (int i = 0, n = static_cast<int>(std::lround(seconds * 60.0f / each)); i < n; ++i) tick();
    }
    Steps steps;
    float each;
    int taken = 0;
    std::size_t most = 0;
    Charges charges;
    Yard yard;
};

void check_flight(float t) {
    Run run(t);
    run.go(1.0f);
    CHECK(run.taken == 60);  // whatever the game's own rate

    // To the ground, where it bounces once and goes off a moment later, near the place it was thrown at.
    run.charges.throw_one(0, kGun, lob(kGun, {508, 500, 100}));
    const Charge& c = run.charges.charges().front();
    CHECK(std::fabs(length(c.x) - 1.0f) < 1e-3f && std::fabs(dot(c.x, c.y)) < 1e-3f && std::fabs(dot(c.y, c.z)) < 1e-3f);
    run.go(0.3f);
    CHECK(run.charges.charges().size() == 1 && run.charges.blasts().empty() && run.charges.charges()[0].at.x > 503.0f);
    run.go(1.0f);
    CHECK(run.charges.charges().empty() && run.yard.went == 1 && std::fabs(run.yard.last_blast.x - 508.0f) < 3.5f);
    run.go(1.0f);
    CHECK(run.yard.bursts == 1 && run.yard.flashes == 2 && run.yard.burns == 19 && run.charges.blasts().empty());
    CHECK(run.charges.clouds().empty() && run.yard.hurts.empty() && run.yard.looks.lines() == 0);
    CHECK(run.yard.particles.glints == 4 && run.yard.particles.flares == 3 && run.yard.particles.flames == 100 && run.yard.particles.sparks == 57);
    run.go(0.1f);
    CHECK(run.yard.looks.quads().empty() && run.most > 100 && run.yard.effects.flash() == 0.0f);
}

void check_blast(float t) {
    for (std::size_t level = 0; level < kLevels; ++level) {
        Run run(t);
        run.yard.foes = {{{506, 500, 101}}, {{508, 500, 101}}, {{506, 520, 101}}, {{506, 498, 101}, 1.0f, true}};
        run.charges.throw_one(level, kGun, lob(kGun, {506, 500, 100}));
        run.go(4.0f);
        const float damage = kRac3Balance.damage[level];
        const auto blasts = std::count_if(run.yard.hurts.begin(), run.yard.hurts.end(), [&](const Hurt& h) { return h.mask == 0x1030000 && h.damage == damage; });
        CHECK(run.yard.went == 1 && blasts == 3);  // each once: both enemies close by and the crate
        CHECK(std::none_of(run.yard.hurts.begin(), run.yard.hurts.end(), [](const Hurt& h) { return h.slot == 2 && h.mask != 0x10000; }));
        const auto acid = std::count_if(run.yard.hurts.begin(), run.yard.hurts.end(), [](const Hurt& h) { return h.mask == 0x110000; });
        CHECK(acid == (level == 2 || level == 3 ? 2 : 0));
        CHECK((run.yard.bolts > 0) == (level >= 1 && level <= 3));
        if (level == 4) {
            // Its small shots, most of which end on the ground.
            CHECK(run.yard.small > 3 && run.yard.particles.debris >= 5 && run.yard.particles.embers > 10);
            for (const Hurt& h : run.yard.hurts) CHECK(h.damage == 40.0f || h.damage == 10.0f);
        } else {
            CHECK(run.yard.small == 0);
        }
        CHECK(run.charges.blasts().empty() && run.charges.clouds().empty() && run.charges.fragments().empty());
        CHECK(run.yard.looks.lines() == 0 && run.yard.looks.arcs() == 0 && run.yard.looks.quads().empty());
        CHECK(run.most < 4000);
        std::printf("V%zu at %.1f: at most %zu quads\n", level + 1, static_cast<double>(t), run.most);
    }
}

void check_reach() {
    // It grows over its burn, up to 6, or 7 at V4 and 11 at V5.
    nitro_launcher::Blast b;
    b.level = 0, b.burns = 20;
    CHECK(b.reach() == 2.0f);
    b.burns = 0;
    CHECK(b.reach() == 6.0f);
    b.level = 3;
    CHECK(b.reach() == 7.0f);
    b.level = 4;
    CHECK(b.reach() == 11.0f);
    b.burns = 30;
    CHECK(b.reach() == 3.0f);

    Run run(1.0f);
    run.charges.throw_one(4, kGun, {0.1f, 0, 0});
    run.go(1.5f);
    run.charges.clear(), run.yard.looks.clear(), run.yard.effects.clear();
    run.tick();
    CHECK(run.charges.blasts().empty() && run.charges.fragments().empty() && run.yard.looks.quads().empty());

    Eye eye;
    eye.at = {500, 500, 105}, eye.forward = unit({1, 0, -1}), eye.up = unit({1, 0, 1});
    run.yard.looks.begin(eye, [](Vec) { return Uv{}; });
    run.yard.looks.landing({504, 500, 100}, {0, 0, 2});
    CHECK(run.yard.looks.quads().size() == 2);
    for (const Quad& q : run.yard.looks.quads()) {
        for (const auto& c : q.corners) CHECK(std::fabs(c.at.z - 100.0f) < 1e-4f && std::fabs(length(c.at - Vec{504, 500, 100}) - 1.41421f) < 1e-3f);
    }
}

void check_looks() {
    // What bends the level stands between a gathering blast and the eye, comes first and hides nothing. No light
    // is added to it but the Eruptor's.
    for (std::size_t level = 0; level < kLevels; ++level) {
        Run run(1.0f);
        run.charges.throw_one(level, kGun, lob(kGun, {506, 500, 100}));
        std::size_t seen = 0;
        for (int i = 0; i < 200 && run.yard.flashes == 0; ++i) {
            run.tick();
            if (run.charges.blasts().empty() || run.charges.blasts()[0].phase != nitro_launcher::Blast::Phase::Gathers) continue;
            const Vec at = run.charges.blasts()[0].at;
            bool first = true;
            for (const Quad& q : run.yard.looks.quads()) {
                CHECK(q.picture != static_cast<int>(Art::Disc) || level == 4);
                if (level == 4) continue;
                CHECK((q.picture != Quad::kBehind) == q.hides);
                if (q.picture != Quad::kBehind) {
                    first = false;
                    continue;
                }
                CHECK(first);
                ++seen;
                for (const Quad::Corner& c : q.corners) {
                    const float nearer = dot(c.at - at, unit(Yard::kEye - at));
                    CHECK(nearer >= 1.99f && nearer <= 3.01f);
                }
            }
        }
        CHECK((seen > 100) == (level < 4));
    }

    Looks looks;
    const std::vector<EffectPicture>& all = looks.use(own_pictures());
    CHECK(all.size() == kArts + 1 && all.back().valid() && all.back().opacity(0.5f, 0.5f) == 1.0f && all.back().opacity(0.0f, 0.0f) == 0.0f);
    Eye eye;
    eye.at = {490, 500, 105}, eye.forward = {1, 0, 0};
    looks.begin(eye, [](Vec) { return Uv{}; });
    looks.shadow({500, 500, 102}, {500, 500, 100}, {0, 0, 2});
    looks.shadow({500, 500, 130}, {500, 500, 100}, {0, 0, 2});  // no smaller than a quarter
    CHECK(looks.quads().size() == 2);
    for (std::size_t i = 0; i < 2; ++i) {
        for (const auto& c : looks.quads()[i].corners) {
            CHECK(std::fabs(c.at.z - 100.025f) < 1e-3f && std::fabs(std::fabs(c.at.x - 500.0f) - (i == 0 ? 0.5625f : 0.1875f)) < 1e-3f);
        }
    }
}

}  // namespace

int main() {
    for (const float t : {1.0f, 1.2f}) {
        check_flight(t);
        check_blast(t);
    }
    check_reach();
    check_looks();
    return report();
}
