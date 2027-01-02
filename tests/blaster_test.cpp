// SPDX-License-Identifier: GPL-3.0-or-later
// The Shock Blaster's shots, charge, beam and lightning, on both kinds of disc, and how they look.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "weapons/shock_blaster/balance_rac3.hpp"
#include "weapons/shock_blaster/blaster.hpp"
#include "weapons/shock_blaster/looks.hpp"

using namespace rac3;
using namespace rac3::shock_blaster;

namespace {

struct Counts final : Particles {
    int embers = 0, puffs = 0, glints = 0, sparks = 0, flames = 0;
    void add(const Ember& e) override {
        ++embers;
        CHECK(e.ticks > 0 && std::isfinite(e.velocity.x) && std::isfinite(e.at.x));
    }
    void add(const Puff&) override { ++puffs; }
    void add(const Glint&) override { ++glints; }
    void add(const Spark&) override { ++sparks; }
    void add(const Flame&) override { ++flames; }
    void add(const Fade&) override {}
    void add(const Flare&) override {}
    void add(const Streak&) override {}
    void add(const Dome&) override {}
    void add(const Debris&) override {}
};

struct Foe {
    Vec at;
    bool crate = false, alive = true, open = false;
    std::vector<float> hits = {};
    std::vector<int> when = {};
    Vec push = {};
};

// Everyone is a ball of radius 0.5. There may be a wall across, at an x.
struct Yard final : Field {
    std::vector<Foe> foes;
    float wall_at = 1e9f;
    int ammo = 50, now = 0;
    int noises[static_cast<std::size_t>(Noise::Count)] = {};
    std::vector<std::pair<int, Noise>> heard_at;

    int heard(Noise n) const { return noises[static_cast<std::size_t>(n)]; }
    bool shot(Vec from, Vec to, Contact& c) override {
        const Vec way = to - from;
        float best = 2.0f;
        for (std::size_t i = 0; i < foes.size(); ++i) {
            if (!foes[i].alive || foes[i].open) continue;
            const float part = std::clamp(dot(foes[i].at - from, way) / dot(way, way), 0.0f, 1.0f);
            if (part >= best || length(from + way * part - foes[i].at) > 0.5f) continue;
            best = part, c = {from + way * part, static_cast<int>(i), from - to};
        }
        const float wall = (wall_at - from.x) / way.x;
        if (wall > 0.0f && wall < std::min(best, 1.0f)) best = wall, c = {from + way * wall, -1, {-1, 0, 0}};
        return best <= 1.0f;
    }
    std::vector<Body> bodies() override {
        std::vector<Body> all;
        for (std::size_t i = 0; i < foes.size(); ++i) {
            CHECK(!foes[i].open);
            if (foes[i].alive) all.push_back({static_cast<int>(i), foes[i].at, 0.5f, !foes[i].crate, foes[i].crate});
        }
        return all;
    }
    std::uint32_t identity(int) override { return 7; }
    std::vector<Candidate> enemies() override {
        std::vector<Candidate> all;
        for (std::size_t i = 0; i < foes.size(); ++i) {
            if (foes[i].alive && !foes[i].crate) all.push_back({{static_cast<int>(i), 7}, foes[i].at, 0.5f, false, 10.0f});
        }
        return all;
    }
    bool aim(Target t, Vec& at) override { return at = foes.at(static_cast<std::size_t>(t.slot)).at, foes[static_cast<std::size_t>(t.slot)].alive; }
    void let_through(int slot) override { foes.at(static_cast<std::size_t>(slot)).open = true; }
    void solid() override {
        for (Foe& f : foes) f.open = false;
    }
    void hurt(const Body& victim, float damage, Vec from, Vec push) override {
        CHECK(std::isfinite(from.x) && std::isfinite(push.x) && damage > 0.0f);
        Foe& f = foes.at(static_cast<std::size_t>(victim.slot));
        CHECK(f.when.empty() || f.when.back() != now);  // one a tick
        f.hits.push_back(damage), f.when.push_back(now), f.push = push;
    }
    bool spend() override { return ammo > 0 && ammo-- > 0; }
    void noise(Noise n) override { ++noises[static_cast<std::size_t>(n)], heard_at.emplace_back(now, n); }
};

// A gun at x = 500 that points along +x.
struct Scene {
    explicit Scene(bool is_pal, std::size_t at_level) : pal(is_pal), level(at_level), blaster(is_pal), looks(is_pal) {}
    bool pal;
    std::size_t level;
    Blaster blaster;
    Looks looks;
    Yard yard;
    Counts counts;
    std::size_t most = 0;
    bool first_person = false, was = false;

    void run(int ticks, bool held) {
        for (int i = 0; i < ticks; ++i) {
            Stance s;
            s.gun = {500, 500, 101}, s.muzzle = {501, 500, 101}, s.tip = {501, 500, 101.1f};
            s.x = s.z = s.up = {0, 0, 1}, s.y = {-1, 0, 0}, s.aim = s.ahead = {1, 0, 0};
            s.hero = {500, 500, 100}, s.eye = first_person ? Vec{500.8f, 500, 101.2f} : Vec{494, 500, 103};
            s.first_person = first_person;
            blaster.tick({held, held && !was, true, false, yard.ammo, level}, s, kRac3Balance, yard);
            blaster.step(yard);
            looks.tick(blaster, true, level, {s.eye, {1, 0, 0}, {0, 0, 1}}, counts);
            blaster.done();
            was = held, ++yard.now;
            most = std::max(most, looks.quads().size());
            for (const Quad& q : looks.quads()) {
                CHECK(q.picture >= 0 && q.picture < static_cast<int>(kArts));
                for (const Quad::Corner& c : q.corners) {
                    CHECK(std::isfinite(c.at.x + c.at.y + c.at.z + c.uv.u + c.uv.v) && c.at.x > s.eye.x && std::fabs(c.uv.u) < 10.0f);
                }
            }
        }
    }
};

void check_v1(bool pal) {
    Scene s(pal, 0);
    // In the middle, off the cone, behind a wall and too far.
    s.yard.foes = {{{504, 500, 101}}, {{504, 506, 101}}, {{521, 500, 101}}, {{502, 500, 101}, true}};
    s.yard.wall_at = 515.0f;
    s.run(1, true);
    CHECK(s.yard.ammo == 49 && s.blaster.busy() && s.yard.foes[0].hits.empty());
    s.run(2, true);
    CHECK(s.yard.heard(Noise::Shot) == 1 && s.yard.foes[0].hits == std::vector<float>{2.0f});
    CHECK(s.yard.foes[1].hits.empty() && s.yard.foes[2].hits.empty() && s.yard.foes[3].hits == std::vector<float>{2.0f});
    CHECK(s.yard.foes[0].push.x > 1.4f && !s.yard.foes[0].open);
    CHECK(s.counts.embers == 23 * 15 && s.counts.puffs == 20 && s.counts.sparks == 2 && s.counts.flames == 0);
    // Held, it fires again half a second after its hit.
    const int every = (pal ? 25 : 30) + 2;
    s.run(every * 3, true);
    CHECK(s.yard.foes[0].hits.size() == 4 && s.yard.foes[0].when[1] - s.yard.foes[0].when[0] == every);
    CHECK(s.yard.ammo == 46 && !s.blaster.charging() && s.most > 300 && s.most <= kMostQuads);
    s.run(120, false);
    CHECK(s.yard.heard(Noise::Ready) >= 1 && !s.blaster.busy() && s.looks.quads().size() == 1);

    // Out of ammo it clicks once a press, and once after the last round.
    s.yard.ammo = 1;
    s.run(120, true);
    CHECK(s.yard.heard(Noise::Empty) == 1);
    s.run(5, false);
    s.run(120, true);
    CHECK(s.yard.heard(Noise::Empty) == 2);
}

// Each pellet loses its strength with the distance.
void check_distance() {
    const float at[] = {508.0f, 513.5f, 518.0f, 525.0f}, damage[] = {2.0f, 1.5f, 1.0f, 0.25f};
    for (std::size_t i = 0; i < 4; ++i) {
        float seen = 0.0f;
        for (int shot = 0; shot < 40 && seen == 0.0f; ++shot) {
            Scene s(false, 0);
            s.blaster = Blaster(false, static_cast<std::uint32_t>(shot + 1));
            for (int k = 0; k < 9; ++k) s.yard.foes.push_back({{at[i], 500.0f + static_cast<float>(k % 3 - 1), 101.0f + static_cast<float>(k / 3 - 1)}});
            s.run(4, true);
            for (const Foe& f : s.yard.foes) {
                for (const float h : f.hits) seen = std::max(seen, h);
            }
        }
        CHECK(seen == damage[i]);
    }
}

void check_charge(bool pal) {
    const int full = pal ? 66 : 79;
    Scene s(pal, 1);
    s.yard.foes = {{{504, 500, 101}}};
    s.run(full, true);
    // One shot at the press, and no more while it charges. On PAL the gun is ready again in the last tick that a press
    // is waited with, so there are two, as RAC3's code has it there.
    const std::size_t shots = pal ? 2 : 1;
    CHECK(s.yard.foes[0].hits == std::vector<float>(shots, 2.5f) && s.blaster.charged());
    CHECK(s.yard.ammo == 50 - static_cast<int>(shots));
    s.run(4, false);
    CHECK(s.yard.foes[0].hits.back() == 7.5f && s.yard.foes[0].hits.size() == shots + 1 && s.yard.ammo == 49 - static_cast<int>(shots));
    CHECK(s.counts.flames > 0 && s.blaster.rings() > 0);
    s.run(100, false);
    // Let go too soon, nothing more comes.
    s.run(full - 1, true);
    s.run(40, false);
    CHECK(s.yard.foes[0].hits.size() == 2 * shots + 1 && s.blaster.arcs().empty());
    CHECK(s.most <= kMostQuads);
}

void check_cannon(bool pal) {
    const int full = pal ? 66 : 79;
    Scene s(pal, 4);
    // Near, far off behind a wall, beside the beam, and out of its reach.
    s.yard.foes = {{{505, 500, 101}}, {{538, 500, 101}}, {{520, 503, 101}}, {{545, 500, 101}}};
    s.yard.wall_at = 530.0f;
    s.run(full, true);
    CHECK(s.yard.foes[0].hits == std::vector<float>{5.0f} && s.yard.foes[1].hits.empty() && s.yard.ammo == 49);
    const auto shots = s.yard.foes[2].hits.size();
    s.run(1, false);
    CHECK(s.yard.ammo == 39 && s.yard.foes[0].hits.back() == 50.0f && s.yard.foes[1].hits == std::vector<float>{50.0f});
    s.run(60, false);
    // Once for the whole beam.
    CHECK(s.yard.foes[0].hits.size() == 2 && s.yard.foes[1].hits.size() == 1 && s.yard.foes[2].hits.size() == shots && s.yard.foes[3].hits.empty());
    CHECK(s.yard.heard(Noise::Beam) == 1 && s.yard.heard(Noise::Shot) == 1 && s.yard.heard(Noise::Ready) == 2 && s.blaster.beam() == 0);
    CHECK(s.most > 300 && s.most <= kMostQuads);
    // With fewer rounds the beam takes what is left.
    s.yard.ammo = 4;
    s.run(full, true);
    s.run(40, false);
    CHECK(s.yard.ammo == 0 && s.yard.heard(Noise::Beam) == 2);
}

void check_lightning(bool pal) {
    for (const std::size_t level : {std::size_t{2}, std::size_t{3}}) {
        Scene s(pal, level);
        // One that is hit, one beside it out of the shot, and one too far from it.
        s.yard.foes = {{{503, 500, 101}}, {{503, 506, 101}}, {{503, 520, 101}}};
        s.run(3, true);
        const float shot = level == 2 ? 3.0f : 4.0f;
        CHECK(s.yard.foes[0].hits == std::vector<float>{shot} && s.yard.foes[1].hits.empty());
        CHECK(s.blaster.arcs().empty() == (level == 2));
        s.run(12, false);
        CHECK(s.yard.foes[1].hits == (level == 2 ? std::vector<float>{} : std::vector<float>{1.0f}) && s.yard.foes[2].hits.empty());
        CHECK(s.counts.glints == (level == 2 ? 0 : 20));
        s.run(60, false);
        CHECK(s.blaster.arcs().empty());
    }
    // One whose foe is gone on the way hurts nobody.
    Scene s(pal, 3);
    s.yard.foes = {{{503, 500, 101}}, {{503, 506, 101}}};
    s.run(5, true);
    s.yard.foes[0].alive = s.yard.foes[1].alive = false;
    s.run(60, false);
    CHECK(s.yard.foes[1].hits.empty());
}

// In first person he waits before the first shot, and the pellets that start behind his eye are cut, not left out.
void check_first_person(bool pal) {
    Scene s(pal, 0);
    s.first_person = true;
    s.run(pal ? 32 : 39, true);
    CHECK(s.yard.ammo == 50);
    s.run(4, true);
    CHECK(s.yard.ammo == 49 && s.looks.quads().size() > 23 * 3);
}

// Many at once, at the worst moment for the frame rate.
void check_crowd() {
    Scene s(false, 4);
    for (int i = 0; i < 30; ++i) s.yard.foes.push_back({{505.0f + static_cast<float>(i % 6) * 2.0f, 496.0f + static_cast<float>(i / 6) * 2.0f, 101}});
    for (int i = 0; i < 12; ++i) s.run(10, true), s.run(20, false);
    CHECK(s.most <= kMostQuads && s.blaster.arcs().size() <= kMostArcs && !s.blaster.arcs().empty());
    s.blaster.clear(), s.looks.clear();
    CHECK(s.blaster.arcs().empty() && s.looks.quads().empty() && !s.blaster.busy());
}

}  // namespace

int main() {
    for (const bool pal : {false, true}) {
        check_v1(pal);
        check_charge(pal);
        check_cannon(pal);
        check_lightning(pal);
        check_first_person(pal);
    }
    check_distance();
    check_crowd();
    CHECK(own_pictures().size() == kArts);
    for (const EffectPicture& p : own_pictures()) CHECK(p.valid());
    return report();
}
