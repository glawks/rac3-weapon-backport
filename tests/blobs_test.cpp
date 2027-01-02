// SPDX-License-Identifier: GPL-3.0-or-later
// The Infector's blobs, V5's bomb and its burst, and what becomes of the infected, on both kinds of disc, and how all of
// it looks.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

#include "weapons/infector/balance_rac3.hpp"
#include "weapons/infector/blobs.hpp"
#include "weapons/infector/infection.hpp"
#include "weapons/infector/looks.hpp"

using namespace rac3;
using namespace rac3::infector;

namespace {

struct Foe {
    Vec at;
    float health = 10.0f, most = 10.0f;
    bool crate = false, boss = false;
    int kills = 0, smashed = 0;
};

// A floor at 100, and everyone on it a ball of radius 0.5 whose middle is 0.5 up.
struct Yard final : Field, Ward {
    explicit Yard(bool pal) : infections(pal) {}
    std::vector<Foe> foes;
    Infections infections;
    int noises[static_cast<std::size_t>(Noise::Count)] = {};
    std::vector<int> infected_for;

    int heard(Noise n) const { return noises[static_cast<std::size_t>(n)]; }
    Target target(std::size_t i) const { return {static_cast<int>(i), static_cast<std::uint32_t>(i) + 70}; }
    Swept sweep(const Sweep& s) override {
        Swept out;
        out.at = s.to, out.velocity = s.velocity;
        if (s.to.z - s.radius >= 100.0f) return out;
        out.hit = true, out.normal = {0, 0, 1}, out.surface = 2;
        out.at.z = 100.0f + s.radius, out.velocity.z = std::fabs(s.velocity.z) * s.keep;
        return out;
    }
    std::vector<Near> near(Vec centre, float reach) override {
        std::vector<Near> all;
        for (std::size_t i = 0; i < foes.size(); ++i) {
            const Foe& f = foes[i];
            if ((!f.crate && f.health <= 0.0f) || length(f.at + Vec{0, 0, 0.5f} - centre) > reach + 0.5f) continue;
            Near n;
            n.target = target(i), n.place = f.at, n.aim = f.at + Vec{0, 0, 0.7f}, n.health = f.health;
            n.breakable = f.crate, n.immune = f.boss, n.infected = infections.find(n.target) != nullptr;
            all.push_back(n);
        }
        std::stable_sort(all.begin(), all.end(), [&](const Near& a, const Near& b) { return length(a.place - centre) < length(b.place - centre); });
        return all;
    }
    void infect(const Near& n, int ticks) override {
        infected_for.push_back(ticks);
        infections.infect(n.target, n.place, ticks);
    }
    void smash(Vec centre, float reach) override {
        for (Foe& f : foes) f.smashed += f.crate && length(f.at - centre) < reach + 0.5f;
    }
    void noise(Noise n, Vec) override { ++noises[static_cast<std::size_t>(n)]; }

    bool look(Target t, Patient& out) override {
        const Foe& f = foes[static_cast<std::size_t>(t.slot)];
        out = {t, f.at, f.health, f.most};
        return true;
    }
    std::vector<Patient> everyone() override {
        std::vector<Patient> all;
        for (std::size_t i = 0; i < foes.size(); ++i) {
            if (!foes[i].crate && foes[i].health > 0.0f) all.push_back({target(i), foes[i].at, foes[i].health, foes[i].most});
        }
        return all;
    }
    void weaken(Target t, float health) override { foes[static_cast<std::size_t>(t.slot)].health = health; }
    void kill(Target t) override {
        Foe& f = foes[static_cast<std::size_t>(t.slot)];
        ++f.kills, f.health = 0.0f;
    }
};

constexpr Vec kEye = {495, 500, 103};

void fly(Blobs& blobs, Yard& yard, int ticks, std::size_t level = 0) {
    for (int i = 0; i < ticks; ++i) blobs.step(level, kRac3Balance, kEye, yard);
}

void check_disc(bool pal) {
    {   // Alone it bounces along, slower and slower, until its time is over.
        Yard yard(pal);
        Blobs blobs(pal);
        blobs.shoot({500, 500, 101}, {1, 0, 0});
        CHECK(blobs.blobs().size() == 1 && blobs.blobs()[0].velocity.x == 0.2f && blobs.blobs()[0].size < 0.0177f);
        fly(blobs, yard, 100);
        CHECK(blobs.blobs().size() == 1 && blobs.blobs()[0].at.x > 510.0f && yard.heard(Noise::Bounce) >= 2);
        CHECK(std::fabs(length(blobs.blobs()[0].x) - 1.0f) < 1e-3f && std::fabs(dot(blobs.blobs()[0].x, blobs.blobs()[0].y)) < 1e-3f);
        fly(blobs, yard, 420);
        CHECK(blobs.blobs().empty() && yard.heard(Noise::Burst) == 1 && yard.infected_for.empty());
    }
    {   // Off the ground it turns to an enemy beside its way, and infects it. Nobody is hurt.
        Yard yard(pal);
        yard.foes = {{{503, 502.5f, 100}}};
        Blobs blobs(pal);
        blobs.shoot({500, 500, 100.3f}, {1, 0, 0});
        fly(blobs, yard, 60);
        CHECK(blobs.blobs().empty() && yard.infected_for == std::vector<int>{540} && yard.foes[0].health == 10.0f);
        CHECK(infection_ticks(kRac3Balance.power[3], 10.0f) == 1200 && infection_ticks(9.0f, 0.0f) == 0);
    }
    {   // One that is nearly dead is infected on the way to the next.
        Yard yard(pal);
        yard.foes = {{{502, 500, 100}, 2.0f}, {{506, 500, 100}}};
        Blobs blobs(pal);
        blobs.shoot({500, 500, 101}, {1, 0, 0});
        // A blob that is still over the infected one bursts there, as in RAC3: it goes on for one tick only.
        fly(blobs, yard, 12);
        CHECK(yard.infected_for.size() == 1 && yard.infections.find(yard.target(0)) != nullptr);
    }
    {   // A boss is not infected, and a crate is only hit.
        Yard yard(pal);
        yard.foes = {{{503, 500, 100}, 50.0f, 50.0f, false, true}, {{502.8f, 500.8f, 100}, 1.0f, 1.0f, true}};
        Blobs blobs(pal);
        blobs.shoot({500, 500, 100.8f}, {1, 0, 0});
        fly(blobs, yard, 60);
        CHECK(blobs.blobs().empty() && yard.infected_for.empty() && yard.foes[1].smashed == 1);
    }
    {   // V5: everyone within 5 of where it lands, and six more blobs.
        Yard yard(pal);
        yard.foes = {{{508, 500, 100}}, {{510, 504, 100}, 20.0f, 20.0f}, {{520, 500, 100}}};
        Blobs blobs(pal);
        blobs.throw_bomb({500, 500, 101}, {0.25f, 0, 0.05f});
        int ticks = 0;
        while (yard.heard(Noise::BombBurst) == 0 && ticks < 200) fly(blobs, yard, 1, 4), ++ticks;
        CHECK(ticks < 60 && yard.infected_for.size() == 2 && yard.infections.find(yard.target(2)) == nullptr);
        CHECK(std::count(yard.infected_for.begin(), yard.infected_for.end(), 1800) == 1 && std::count(yard.infected_for.begin(), yard.infected_for.end(), 900) == 1);
        CHECK(blobs.blobs().size() == 6 && blobs.bursts().size() == 1 && blobs.bursts()[0].left == (pal ? 58 : 70));
        CHECK(std::count_if(blobs.blobs().begin(), blobs.blobs().end(), [](const Blob& b) { return b.kind == Blob::Kind::Ball && b.velocity.z > 0.0f; }) == 5);
        // Again for the same ones: their time starts anew.
        blobs.clear();
        CHECK(blobs.blobs().empty() && blobs.bursts().empty());
    }
    const int second = pal ? 50 : 60;
    {   // The infected go for the others and not for each other. With nobody left but the hero they die.
        Yard yard(pal);
        yard.foes = {{{500, 500, 100}}, {{502, 500, 100}}, {{505, 500, 100}}, {{506, 500, 115}}};
        yard.infections.infect(yard.target(0), yard.foes[0].at, 5000);
        yard.infections.infect(yard.target(1), yard.foes[1].at, 5000);
        yard.infections.step(kRac3Balance, yard);
        CHECK(yard.infections.all().size() == 2 && yard.infections.all()[0].prey.slot == 2 && yard.infections.all()[1].prey.slot == 2);
        for (int i = 0; i < second * 3; ++i) yard.infections.step(kRac3Balance, yard);
        CHECK(yard.foes[0].kills == 0);
        yard.foes[2].health = 0.0f;
        yard.infections.step(kRac3Balance, yard);
        yard.infections.step(kRac3Balance, yard);
        CHECK(yard.foes[0].kills == 1 && yard.foes[1].kills == 1 && yard.foes[3].kills == 0 && yard.infections.all().empty());
    }
    {   // After five seconds it loses health, a fifth of a hundredth a tick, and with its time it is well again.
        Yard yard(pal);
        yard.foes = {{{500, 500, 100}}, {{502, 500, 100}}};
        yard.infections.infect(yard.target(0), yard.foes[0].at, second * 5 + 100);
        for (int i = 0; i < second * 5; ++i) yard.infections.step(kRac3Balance, yard);
        CHECK(yard.foes[0].health == 10.0f);
        for (int i = 0; i < 99; ++i) yard.infections.step(kRac3Balance, yard);
        CHECK(std::fabs(yard.foes[0].health - 8.02f) < 0.01f && yard.infections.all().size() == 1);
        yard.infections.step(kRac3Balance, yard);
        CHECK(yard.infections.all().empty() && yard.foes[0].kills == 0 && yard.foes[1].health == 10.0f);
        // One with next to no health dies of it at once.
        yard.foes[0].health = 1.0f;
        yard.infections.infect(yard.target(0), yard.foes[0].at, 3000);
        yard.infections.step(kRac3Balance, yard);
        CHECK(yard.foes[0].kills == 1);
    }
    {   // Looks: every quad is where it can be drawn, and never too many.
        Yard yard(pal);
        yard.foes = {{{508, 500, 100}}};
        Blobs blobs(pal);
        Looks looks(Pace{pal});
        const Looks::Ground ground = [](Vec from, float down, Vec& at, Vec& normal) {
            at = {from.x, from.y, 100.0f}, normal = {0, 0, 1};
            return from.z >= 100.0f && from.z - down <= 100.0f;
        };
        const Eye eye{kEye, {1, 0, 0}, {0, 0, 1}};
        EnemyBody limbs, points;
        limbs.limbs = {{{508, 500, 101}, {508, 500, 102}, 0.4f, false}, {{508, 500, 100.5f}, {}, 0.4f, true}};
        points.points = {{507, 500, 101}, {507, 501, 101}};
        std::size_t most = 0;
        for (int i = 0; i < 400; ++i) {
            if (i % 90 == 0) blobs.throw_bomb({500, 500, 101}, {0.25f, 0, 0.05f});
            looks.start(eye, {500, 500, 100});
            if (i % 45 == 0) {
                blobs.shoot({500, 500, 101}, {1, 0, 0});
                looks.spray(static_cast<std::size_t>(i / 45 % 4), {500, 500, 101}, {1, 0, 0}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, ground);
            }
            looks.idle({500, 500, 101}, i % 2 == 0);
            fly(blobs, yard, 1, 4);
            looks.shots(blobs, ground);
            looks.infected(limbs), looks.infected(points), looks.infected({});
            looks.landing({510, 500, 100}, {0, 0, 1});
            looks.finish();
            most = std::max(most, looks.quads().size());
            for (const Quad& q : looks.quads()) {
                CHECK(q.picture >= 0 && q.picture < static_cast<int>(kArts) && !q.hides);
                for (const Quad::Corner& c : q.corners) CHECK(std::isfinite(c.at.x) && std::isfinite(c.at.z) && length(c.at - Vec{505, 500, 102}) < 60.0f);
            }
        }
        CHECK(most > 200 && most <= kMostQuads);
        looks.clear();
        looks.start(eye, {500, 500, 100}), looks.finish();
        CHECK(looks.quads().empty());
        const std::vector<EffectPicture> own = own_pictures();
        CHECK(own.size() == kArts && std::all_of(own.begin(), own.end(), [](const EffectPicture& p) { return p.valid(); }));
    }
}

}  // namespace

int main() {
    check_disc(false);
    check_disc(true);
    return report();
}
