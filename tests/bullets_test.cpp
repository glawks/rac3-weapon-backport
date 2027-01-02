// SPDX-License-Identifier: GPL-3.0-or-later
// The N60 Storm's firing, its bullets off walls and into enemies, V5's homing and the lightning, on both kinds of
// disc, and how they look.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "weapons/n60_storm/balance_rac3.hpp"
#include "weapons/n60_storm/looks.hpp"
#include "weapons/n60_storm/storm.hpp"

using namespace rac3;
using namespace rac3::n60_storm;

namespace {

struct Counts final : Particles {
    int embers = 0, sparks = 0, glares = 0, domes = 0;
    void add(const Ember& e) override {
        ++embers;
        CHECK(e.ticks > 0 && std::isfinite(e.velocity.x) && std::isfinite(e.at.x));
    }
    void add(const Spark& s) override { sparks += s.trail ? 1 : 0; }
    void add(const Glare& g) override {
        ++glares;
        CHECK(length(g.velocity) < 40.0f);
    }
    void add(const Dome&) override { ++domes; }
    void add(const Flame&) override {}
    void add(const Fade&) override {}
    void add(const Flare&) override {}
    void add(const Streak&) override {}
};

enum class Kind { Enemy, Crate, Steel, Other };
struct Foe {
    Vec at;
    Kind kind = Kind::Enemy;
    bool alive = true;
    std::vector<float> hits = {};
    std::vector<int> when = {};
    Vec push = {};
};

// Everyone is a ball of radius 0.5. There may be a wall across, at an x, that faces the gun and is met from both sides.
struct Yard final : Field {
    std::vector<Foe> foes;
    float wall_at = 1e9f;
    int ammo = 300, now = 0;
    int noises[static_cast<std::size_t>(Noise::Count)] = {};
    std::vector<int> shots;

    int heard(Noise n) const { return noises[static_cast<std::size_t>(n)]; }
    bool shot(Vec from, Vec to, Contact& c) override {
        const Vec way = to - from;
        float best = 2.0f;
        for (std::size_t i = 0; i < foes.size(); ++i) {
            if (!foes[i].alive) continue;
            const float part = std::clamp(dot(foes[i].at - from, way) / dot(way, way), 0.0f, 1.0f);
            if (part >= best || length(from + way * part - foes[i].at) > 0.5f) continue;
            best = part, c = {from + way * part, static_cast<int>(i), {-1, 0, 0}};
        }
        const float wall = (wall_at - from.x) / way.x;
        if (wall > 0.0f && wall < std::min(best, 1.0f)) best = wall, c = {from + way * wall, -1, {-3, 0, 0}};
        return best <= 1.0f;
    }
    std::vector<Body> bodies() override {
        std::vector<Body> all;
        for (std::size_t i = 0; i < foes.size(); ++i) {
            const Kind k = foes[i].kind;
            if (foes[i].alive) all.push_back({static_cast<int>(i), foes[i].at, 0.5f, k == Kind::Enemy, k == Kind::Crate || k == Kind::Steel});
        }
        return all;
    }
    bool known(int slot) const { return slot >= 0 && static_cast<std::size_t>(slot) < foes.size(); }
    std::uint32_t identity(int slot) override {
        if (!known(slot)) return 0;
        const Kind k = foes.at(static_cast<std::size_t>(slot)).kind;
        return (k == Kind::Steel ? 502u : k == Kind::Crate ? 500u : 900u) << 16 | 7;
    }
    std::vector<Candidate> enemies() override {
        std::vector<Candidate> all;
        for (std::size_t i = 0; i < foes.size(); ++i) {
            if (foes[i].alive && foes[i].kind == Kind::Enemy) all.push_back({{static_cast<int>(i), identity(static_cast<int>(i))}, foes[i].at, 0.5f, false, 10.0f});
        }
        return all;
    }
    bool aim(Target t, Vec& at) override { return known(t.slot) && (at = foes.at(static_cast<std::size_t>(t.slot)).at, foes[static_cast<std::size_t>(t.slot)].alive); }
    bool follow(Target t, Vec& at) override { return aim(t, at); }
    void hurt(const Body& victim, float damage, Vec from, Vec push) override {
        CHECK(std::isfinite(from.x) && std::isfinite(push.x) && damage > 0.0f);
        Foe& f = foes.at(static_cast<std::size_t>(victim.slot));
        f.hits.push_back(damage), f.when.push_back(now), f.push = push;
    }
    bool spend() override { return ammo > 0 && ammo-- > 0; }
    void noise(Noise n) override {
        ++noises[static_cast<std::size_t>(n)];
        if (n == Noise::Shot) shots.push_back(now);
    }
};

// A gun at x = 500 that points along +x.
struct Scene {
    Scene(bool is_pal, std::size_t at_level) : pal(is_pal), level(at_level), storm(is_pal), looks(is_pal), blasts(counts) {}
    bool pal;
    std::size_t level;
    Storm storm;
    Looks looks;
    Yard yard;
    Counts counts;
    Blasts blasts;
    std::size_t most = 0;
    bool was = false, first_person = false;
    int target = -1;  // whom it is pointed at
    std::vector<Event> events;

    Stance stance() {
        Stance s;
        s.gun = {500, 500, 101};
        s.muzzles = {Vec{501, 500.2f, 101}, Vec{501, 499.8f, 101}};
        s.x = {0, 0, 1}, s.y = {-1, 0, 0}, s.z = {0, 1, 0}, s.aim = {1, 0, 0};
        s.free_aim = first_person;
        if (target >= 0) {
            const Foe& f = yard.foes[static_cast<std::size_t>(target)];
            if (f.alive) s.target = {target, yard.identity(target)}, s.target_at = f.at;
        }
        return s;
    }
    void run(int ticks, bool held) {
        for (int i = 0; i < ticks; ++i) {
            storm.tick({held, held && !was, true, yard.ammo, level}, stance(), kRac3Balance, yard);
            storm.step(yard);
            events.insert(events.end(), storm.events().begin(), storm.events().end());
            const Vec eye = first_person ? Vec{500.8f, 500, 101.2f} : Vec{494, 500, 103};
            looks.tick(storm, 0x1028C8, {eye, {1, 0, 0}, {0, 0, 1}}, counts, blasts);
            blasts.tick(eye);
            storm.done();
            was = held, ++yard.now;
            most = std::max(most, looks.quads().size());
            for (const Quad& q : looks.quads()) {
                CHECK(q.picture >= 0 && q.picture < static_cast<int>(kArts));
                for (const Quad::Corner& c : q.corners) {
                    CHECK(std::isfinite(c.at.x + c.at.y + c.at.z + c.uv.u + c.uv.v) && c.at.x > eye.x && std::fabs(c.uv.u) < 10.0f);
                }
            }
        }
    }
    int seen(Event::Kind kind) const {
        return static_cast<int>(std::count_if(events.begin(), events.end(), [&](const Event& e) { return e.kind == kind; }));
    }
};

void check_rate(bool pal) {
    for (const std::size_t level : {std::size_t{0}, std::size_t{4}}) {
        Scene s(pal, level);
        const int every = level == 0 ? (pal ? 12 : 14) : pal ? 8 : 10;
        s.run(every * 5, true);
        CHECK(s.yard.shots.size() == 5 && s.yard.shots[0] == 0 && s.yard.shots[1] == every && s.yard.shots[4] == 4 * every && s.yard.ammo == 295);
        // V1 to V4 fire at a new press at once. V5 comes to rest first.
        s.run(1, false);
        s.run(1, true);
        s.run(1, false);
        s.run(1, true);
        CHECK(s.yard.shots.size() == (level == 0 ? 7 : 6));
    }
    // Out of ammo it clicks once a press, and once after the last round.
    Scene s(pal, 0);
    s.yard.ammo = 2;
    s.run(100, true);
    CHECK(s.yard.heard(Noise::Shot) == 2 && s.yard.heard(Noise::Empty) == 1 && !s.storm.firing());
    s.run(5, false);
    s.run(50, true);
    CHECK(s.yard.heard(Noise::Empty) == 2);
}

void check_v1(bool pal) {
    Scene s(pal, 0);
    // One in front, and one beside it that the blow reaches.
    s.yard.foes = {{{506, 500, 101}}, {{506, 501.2f, 101}}, {{506, 504, 101}}};
    s.run(1, true);
    CHECK(s.storm.bullets().size() == 1 && length(s.storm.bullets()[0].velocity) >= 60.0f / (pal ? 50.0f : 60.0f) - 0.001f);
    s.run(8, false);
    CHECK(s.yard.foes[0].hits == std::vector<float>{1.5f} && s.yard.foes[1].hits == std::vector<float>{1.5f} && s.yard.foes[2].hits.empty());
    CHECK(s.yard.foes[0].push.x > 0.49f && s.yard.foes[0].push.x < 0.81f);
    CHECK(s.storm.bullets().empty() && s.seen(Event::Kind::Blast) == 1 && s.counts.domes == 1 && s.counts.embers == 0);
    // It ends on a wall, and in the air.
    s.yard.foes.clear(), s.yard.wall_at = 510.0f;
    s.run(1, true), s.run(30, false);
    CHECK(s.seen(Event::Kind::Blast) == 2 && s.seen(Event::Kind::Glance) == 0);
    s.yard.wall_at = 1e9f;
    s.run(1, true);
    s.run(pal ? 24 : 29, false);
    CHECK(s.storm.bullets().size() == 1);
    s.run(1, false);
    CHECK(s.storm.bullets().empty() && s.seen(Event::Kind::Glance) == 1 && s.counts.embers == 8 && s.counts.glares == 0);
    s.run(40, false);
    CHECK(s.looks.quads().size() == 1);  // the lamp
}

void check_ricochet(bool pal) {
    Scene s(pal, 1);
    // Off the wall, and into the one behind the gun.
    s.yard.wall_at = 508.0f;
    s.yard.foes = {{{495, 500, 101}}};
    s.run(1, true), s.run(pal ? 36 : 44, false);
    CHECK(s.seen(Event::Kind::Glance) == 1 && s.yard.foes[0].hits == std::vector<float>{1.75f} && s.storm.bullets().empty());
    CHECK(s.yard.foes[0].push.x < -0.49f && s.counts.embers == 8);
    // Off a thing that is no enemy, without hurting it. A crate takes it.
    s.yard.wall_at = 1e9f;
    s.yard.foes = {{{506, 500, 101}, Kind::Other}};
    s.run(1, true), s.run(60, false);
    CHECK(s.yard.foes[0].hits.empty() && s.seen(Event::Kind::Glance) == 3);
    s.yard.foes = {{{506, 500, 101}, Kind::Crate}};
    s.run(1, true), s.run(60, false);
    CHECK(s.yard.foes[0].hits == std::vector<float>{1.75f} && s.seen(Event::Kind::Glance) == 3);
    // V3's glance has glares.
    Scene third(pal, 2);
    third.yard.wall_at = 508.0f;
    third.run(1, true), third.run(20, false);
    CHECK(third.counts.glares == 8);
}

void check_aim(bool pal) {
    // It shoots at whom it points at, unless he aims himself.
    Scene s(pal, 0);
    s.yard.foes = {{{520, 505, 103}}};
    s.target = 0;
    s.run(14, true), s.run(30, false);
    CHECK(s.yard.foes[0].hits.size() >= 1);
    Scene own(pal, 0);
    own.yard.foes = s.yard.foes, own.yard.foes[0].hits.clear();
    own.target = 0, own.first_person = true;
    own.run(14, true), own.run(30, false);
    CHECK(own.yard.foes[0].hits.empty());
}

void check_v5(bool pal) {
    Scene s(pal, 4);
    // It follows one that moves.
    s.yard.foes = {{{525, 500, 101}}};
    s.target = 0;
    s.run(1, true);
    CHECK(std::fabs(length(s.storm.bullets()[0].velocity) - (pal ? 1.2f : 1.0f)) < 1e-4f);
    for (int i = 0; i < 40; ++i) s.yard.foes[0].at.y += 0.2f, s.run(1, false);
    CHECK(s.yard.foes[0].hits == std::vector<float>{3.5f} && std::fabs(length(s.yard.foes[0].push) - 1.0f) < 1e-4f);
    CHECK(s.seen(Event::Kind::Impact) == 1 && s.events.back().small && s.storm.bullets().empty() && s.counts.sparks == 1 && s.counts.glares >= 10);

    // Off a wall and a wooden crate, which it breaks; a steel one ends it. Nothing hit, it ends in the air.
    s.target = -1, s.yard.foes.clear(), s.yard.wall_at = 506.5f, s.events.clear();
    s.run(1, true), s.run(80, false);
    CHECK(s.seen(Event::Kind::Impact) >= 1 && s.seen(Event::Kind::Impact) <= 2 && !s.events[0].small && s.seen(Event::Kind::Fizzle) == 1 && s.storm.bullets().empty());
    s.yard.wall_at = 1e9f, s.events.clear();
    s.yard.foes = {{{506, 500, 101}, Kind::Crate}};
    s.run(1, true), s.run(12, false);
    CHECK(s.yard.foes[0].hits.size() == 1 && s.storm.bullets().size() == 1 && s.storm.bullets()[0].velocity.x < 0.0f && s.storm.bullets()[0].bounces >= 1);
    s.storm.clear();
    s.yard.foes = {{{506, 500, 101}, Kind::Steel}};
    s.run(1, true), s.run(5, false);
    CHECK(s.storm.bullets().size() == 1 && s.storm.bullets()[0].over);
    // Its tail fades for a while.
    s.run(pal ? 5 : 6, false);
    CHECK(s.storm.bullets().empty());

    // Between a wall and one behind it, it goes through or is gone after eight.
    Scene both(pal, 4);
    both.yard.foes = {{{510, 500, 101}}}, both.yard.wall_at = 506.5f, both.target = 0;
    both.run(1, true), both.run(70, false);
    CHECK(both.storm.bullets().empty() && both.seen(Event::Kind::Impact) <= kMostBounces);
}

void check_lightning(bool pal) {
    for (const std::size_t level : {std::size_t{2}, std::size_t{3}, std::size_t{4}}) {
        Scene s(pal, level);
        // One that is hit, one beside it, and one too far from it.
        s.yard.foes = {{{503, 500, 101}}, {{503, 506, 101}}, {{503, 520, 101}}};
        s.run(4, true);
        CHECK(s.yard.foes[0].hits.size() == 1 && s.storm.arcs().empty() == (level == 2));
        s.run(15, false);
        const float arc = level == 3 ? 0.625f : 0.875f;
        CHECK(s.yard.foes[1].hits == (level == 2 ? std::vector<float>{} : std::vector<float>{arc}) && s.yard.foes[2].hits.empty());
        s.run(60, false);
        CHECK(s.storm.arcs().empty());
    }
}

// Many at once, at the worst moment for the frame rate, and in first person.
void check_crowd() {
    for (const std::size_t level : {std::size_t{1}, std::size_t{3}, std::size_t{4}}) {
        for (const bool eye : {false, true}) {
            Scene s(false, level);
            s.first_person = eye;
            s.yard.wall_at = 512.0f;
            for (int i = 0; i < 12; ++i) s.yard.foes.push_back({{508.0f, 490.0f + static_cast<float>(i) * 2.0f, 101}});
            s.target = 5;
            s.run(400, true);
            CHECK(s.most <= kMostQuads && s.most > 60 && s.storm.arcs().size() <= kMostArcs);
            std::printf("V%d%s: at most %d quads\n", static_cast<int>(level) + 1, eye ? ", first person" : "", static_cast<int>(s.most));
            s.storm.clear(), s.looks.clear();
            CHECK(s.storm.arcs().empty() && s.storm.bullets().empty() && s.looks.quads().empty());
        }
    }
}

void check_gun() {
    Gun gun;
    gun.unfold = 0.3f, gun.rest = 1.0f, gun.kick = 0.35f;
    GunMotion motion;
    CHECK(motion.tick(gun, 0.1f, 0.2f).clip == 0 && motion.tick(gun, 0.1f, 0.5f).clip == 1);
    motion.fired();
    CHECK(motion.tick(gun, 1.0f / 60.0f, 1.0f).clip == 2);
    int ticks = 1;
    while (motion.tick(gun, 1.0f / 60.0f, 1.0f).clip == 2) ++ticks;
    CHECK(ticks == 7);
    GunGlow glow(false);
    CHECK(glow.tick(5, false)[0] == 140.0f && glow.tick(5, true)[2] == 150.0f);
    float least = 255.0f, most = 0.0f;
    for (int i = 0; i < 400; ++i) {
        const auto c = glow.tick(100, i > 200);
        least = std::min(least, c[1]), most = std::max(most, c[1]);
    }
    CHECK(least < 42.0f && most > 178.0f && rumble(false).size() == 9 && rumble(true).size() == 8);
}

}  // namespace

int main() {
    for (const bool pal : {false, true}) {
        check_rate(pal);
        check_v1(pal);
        check_ricochet(pal);
        check_aim(pal);
        check_v5(pal);
        check_lightning(pal);
    }
    check_crowd();
    check_gun();
    CHECK(own_pictures().size() == kArts);
    for (const EffectPicture& p : own_pictures()) CHECK(p.valid());
    return report();
}
