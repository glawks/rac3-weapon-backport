// SPDX-License-Identifier: GPL-3.0-or-later
// The Holo Shield Glove's shields: how they fly, unfold, take hits and end, what they do to enemies at each level, and
// their looks.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "shared/gate.hpp"
#include "weapons/holo_shield/balance_rac3.hpp"
#include "weapons/holo_shield/looks.hpp"
#include "weapons/holo_shield/shields.hpp"
#include "weapons/holo_shield/sides.hpp"

using namespace rac3;
namespace holo = rac3::holo_shield;
using State = holo::Shield::State;

namespace {

struct Hurt {
    int slot;
    std::uint32_t mask;
    float damage;
};

// A floor at 100, and enemies as spheres of half a unit.
struct FakeField final : holo::Field {
    std::vector<holo::Foe> all;
    std::vector<Hurt> hurts;
    int around = 0, unfolds = 0, hits = 0, healed = 0;
    bool may_heal = true;
    int floor_moby = -1;
    Vec floor_at{};

    void foe(int slot, Vec at) { all.push_back({{slot, 7}, at, at + Vec{0, 0, 1}, at + Vec{0, 0, 1}, 0.5f}); }
    bool meets(Vec from, Vec to, Contact& contact) override {
        for (const holo::Foe& f : all) {
            const Vec way = to - from;
            const float t = std::clamp(dot(f.centre - from, way) / std::max(dot(way, way), 1e-9f), 0.0f, 1.0f);
            if (length(from + way * t - f.centre) < f.radius) return contact = {from + way * t, f.target.slot, way * -1.0f}, true;
        }
        if (to.z >= 100.0f) return false;
        contact = {from + (to - from) * ((from.z - 100.0f) / (from.z - to.z)), floor_moby, {0, 0, 1}};
        return true;
    }
    const std::vector<holo::Foe>& foes() override { return all; }
    Target ground(int slot) override { return {slot, 3}; }
    bool follow(Target, Vec& at) override { return at = floor_at, true; }
    void hurt(int slot, std::uint32_t mask, float damage, Vec, Vec) override { hurts.push_back({slot, mask, damage}); }
    void hurt_around(Vec, float reach, float damage, Vec) override {
        CHECK(reach == 1.0f && damage == 5.0f);
        ++around;
    }
    bool heal() override { return may_heal && (++healed, true); }
    void noise(holo::Noise n, Vec) override { ++(n == holo::Noise::Hit ? hits : unfolds); }
};

holo::Master hero(int health = 10) { return {{500, 500, 100}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, health, 10}; }

void step(holo::Shields& s, std::size_t level, FakeField& field, int ticks, const holo::Master& who = hero()) {
    for (int i = 0; i < ticks; ++i) s.step(level, holo::kRac3Balance, who, field, [](const Glint&) {});
}

// Thrown and unfolded.
int stand(holo::Shields& s, std::size_t level, FakeField& field) {
    s.throw_one({500.5f, 500, 101}, {0.07f, 0, 0.05f}, hero(), holo::kRac3Balance);
    int ticks = 0;
    while (s.all().back().state != State::Stands && ticks < 400) step(s, level, field, 1), ++ticks;
    return ticks;
}

void life(bool pal) {
    FakeField field;
    holo::Shields s(holo::Pace{pal});
    const int ticks = stand(s, 0, field);
    const holo::Shield& one = s.all().front();
    CHECK(ticks > 40 && ticks < 120 && field.around == 1 && field.unfolds == 1);
    CHECK(one.width >= 2.0f && one.width < 2.1f && one.height >= 1.2f && one.height < 1.3f && one.hits == 4);
    CHECK(one.at.z > 101.0f && one.at.z < 101.6f && one.at.x > 502.0f);
    CHECK(std::fabs(one.rim(0).y - 502.12f) < 0.15f && std::fabs(one.rim(3).z - one.at.z - 1.27f) < 0.1f);

    // It stands for 15 seconds, pulses in the last four, and folds.
    step(s, 0, field, pal ? 550 : 660);
    CHECK(s.all().front().alarm == 0.0f);
    step(s, 0, field, 5);
    CHECK(s.all().front().alarm != 0.0f && holo::Looks::body_colour(s.all().front()).z < 1.0f);
    step(s, 0, field, pal ? 190 : 230);
    CHECK(s.all().front().state == State::Stands);
    step(s, 0, field, pal ? 6 : 7);
    CHECK(s.all().front().state == State::Folds);
    step(s, 0, field, 22);
    CHECK(s.out() == 0);

    // No more than four, and each ends when he leaves it behind.
    for (int i = 0; i < 6; ++i) s.throw_one({500.5f, 500, 101}, {0.07f, 0, 0.05f}, hero(), holo::kRac3Balance);
    CHECK(s.out() == holo::kMostShields);
    step(s, 0, field, 150);
    holo::Master away = hero();
    away.at.x += 50.0f;
    step(s, 0, field, 1, away);
    CHECK(std::all_of(s.all().begin(), s.all().end(), [](const holo::Shield& x) { return x.state == State::Folds; }));
    s.clear();
    // Out of the level it is gone.
    s.throw_one({1020.9f, 500, 101}, {0.3f, 0, 0}, hero(), holo::kRac3Balance);
    step(s, 0, field, 1);
    CHECK(s.out() == 0);
}

void hits(bool pal) {
    FakeField field;
    holo::Shields s(holo::Pace{pal});
    s.throw_one({500.5f, 500, 101}, {0.07f, 0, 0.05f}, hero(), holo::kRac3Balance);
    s.strike(s.all().front().id);
    CHECK(s.all().front().state == State::Flies);  // not before it stands
    step(s, 0, field, 120);
    const std::uint32_t id = s.all().front().id;
    for (int i = 0; i < 4; ++i) {
        CHECK(s.out() == 1 && s.all().front().state == State::Stands && s.all().front().hits == 4 - i);
        s.strike(id);
        step(s, 0, field, 1);
        s.strike(id);  // the same half second costs it nothing
        CHECK(s.all().front().whole() && s.all().front().hits == 3 - i && field.hits == i + 1);
        step(s, 0, field, pal ? 23 : 28);
        CHECK(s.all().front().state == State::Struck);
        step(s, 0, field, 2);
    }
    step(s, 0, field, 1);
    CHECK(s.all().front().state == State::Folds && field.hurts.empty());
}

// On something that moves it moves along.
void rides() {
    FakeField field;
    field.floor_moby = 4, field.floor_at = {10, 10, 10};
    holo::Shields s(holo::Pace{});
    stand(s, 0, field);
    const Vec before = s.all().front().at;
    field.floor_at = {11, 10, 12};
    step(s, 0, field, 1);
    CHECK(length(s.all().front().at - before - Vec{1, 0, 2}) < 1e-3f);
}

// V2 on: it takes health from enemies near it for him, while he is hurt, and each costs it a hit.
void drains(bool pal) {
    FakeField field;
    field.foe(9, {506, 503, 100});
    holo::Shields s(holo::Pace{pal});
    stand(s, 1, field);
    step(s, 1, field, 200);
    CHECK(field.hurts.empty() && field.healed == 0 && s.all().front().links.empty());  // he is well
    step(s, 0, field, 200, hero(5));
    CHECK(field.hurts.empty());  // V1 does not
    step(s, 1, field, pal ? 36 : 44, hero(5));
    CHECK(field.healed == 0 && s.all().front().links.size() == 2);
    step(s, 1, field, 2, hero(5));
    CHECK(field.healed == 1 && s.all().front().hits == 3);
    field.may_heal = false;  // so that the shield outlives it
    step(s, 1, field, pal ? 113 : 134, hero(5));
    CHECK(field.hurts.size() == 1 && field.hurts[0].slot == 9 && field.hurts[0].damage == 1.0f);
    // One that is gone is let go.
    field.all.clear();
    const int healed = field.healed;
    step(s, 1, field, 100, hero(5));
    CHECK(field.healed == healed && field.hurts.size() == 1);
}

void answers(bool pal) {
    // V3 and V4: lightning at one enemy near it.
    for (const std::size_t level : {std::size_t{2}, std::size_t{3}}) {
        FakeField field;
        field.foe(9, {508, 502, 100}), field.foe(10, {508, 497, 100}), field.foe(11, {530, 500, 100});
        holo::Shields s(holo::Pace{pal});
        stand(s, level, field);
        s.strike(s.all().front().id);
        step(s, level, field, 1);
        CHECK(s.all().front().charge == 1);
        step(s, level, field, 40);
        CHECK(field.hurts.size() == 1 && field.hurts[0].slot == 9 && field.hurts[0].mask == 0x410000 && field.hurts[0].damage == (level == 2 ? 20.0f : 25.0f));
        CHECK(s.all().front().charge == 0 && s.bolts().empty());
    }
    // V5: three pulses, each at another enemy.
    FakeField field;
    for (int i = 0; i < 4; ++i) field.foe(9 + i, {510, 494.0f + 4.0f * static_cast<float>(i), 100});
    field.foe(20, {540, 500, 100});
    holo::Shields s(holo::Pace{pal});
    stand(s, 4, field);
    s.strike(s.all().front().id);
    std::size_t bursts = 0;
    for (int i = 0; i < 90; ++i) step(s, 4, field, 1), bursts += s.bursts().size();
    CHECK(field.hurts.size() == 3 && bursts == 3 && s.pulses().empty());
    for (std::size_t i = 0; i < field.hurts.size(); ++i) CHECK(field.hurts[i].slot == 9 + static_cast<int>(i) && field.hurts[i].damage == 7.5f);
}

void side() {
    const holo::Side a = {1, {500, 500, 101}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, 2.1f, 1.27f};
    CHECK(a.crossed({498, 500, 101}, {502, 500, 101}) && a.crossed({502, 501.5f, 101}, {498, 501.5f, 101}));
    CHECK(!a.crossed({498, 502.2f, 101}, {502, 502.2f, 101}) && !a.crossed({498, 500, 102.3f}, {502, 500, 102.3f}));
    CHECK(!a.crossed({498, 500, 101}, {499.5f, 500, 101}) && !a.crossed({498, 501.9f, 101.9f}, {502, 501.9f, 101.9f}));
}

// Two weapons can wait for the enemies' updates at once, one inside the other.
void gate() {
    struct User final : Gate::User {
        std::vector<int>* log = nullptr;
        int id = 0;
        bool takes = false;
        void before_update(int) override { log->push_back(id); }
        void after_update(int) override { log->push_back(-id); }
        bool hit(std::uint32_t, std::uint32_t) override { return takes; }
    } a, b;
    std::vector<int> log;
    a.log = b.log = &log, a.id = 1, b.id = 2, b.takes = true;
    Gate g;
    g.take(&a), g.take(&b), g.take(&a);
    g.before_update(5), g.after_update(5);
    CHECK((log == std::vector<int>{1, 2, -2, -1}) && g.hit(1, 2));
    g.leave(&b);
    CHECK(!g.hit(1, 2));
    g.leave(&a), log.clear(), g.before_update(5);
    CHECK(log.empty());
}

struct NoParticles final : Particles {
    int count = 0;
    void add(const Ember&) override { ++count; }
    void add(const Fade&) override { ++count; }
    void add(const Flame&) override { ++count; }
    void add(const Flare&) override { ++count; }
    void add(const Streak&) override { ++count; }
    void add(const Dome&) override { ++count; }
};

// Every quad is a real one in one of the pictures, and there are never too many.
void looks(std::size_t level, bool pal) {
    FakeField field;
    for (int i = 0; i < 4; ++i) field.foe(9 + i, {508, 494.0f + 4.0f * static_cast<float>(i), 100});
    holo::Shields s(holo::Pace{pal});
    holo::Looks art(holo::Pace{pal});
    NoParticles particles;
    Blasts blasts(particles);
    const Eye eye = {{494, 499, 103}, unit({1, 0.1f, -0.2f}), unit({0.2f, 0, 1})};
    std::size_t most = 0;
    for (int i = 0; i < 700; ++i) {
        if (i % 20 == 0 && s.out() < 4) s.throw_one({500.5f, 500, 101}, {0.07f, 0, 0.05f}, hero(5), holo::kRac3Balance);
        if (i > 150 && i % 50 == 0) s.strike(s.all().empty() ? 0 : s.all().front().id);
        step(s, level, field, 1, hero(5));
        art.start(eye);
        art.shields(s, level, {500, 500, 101}, blasts);
        art.glove({500, 499.5f, 101});
        art.landing({505, 500, 100}, {0, 0, 1}, i % 2 == 0);
        art.finish();
        blasts.tick(eye.at);
        most = std::max(most, art.quads().size());
        for (const Quad& q : art.quads()) {
            bool fine = q.picture >= 0 && q.picture < static_cast<int>(holo::kArts) && !q.hides;
            for (const Quad::Corner& c : q.corners) fine = fine && std::isfinite(length(c.at)) && length(c.at - Vec{503, 500, 101}) < 60.0f;
            CHECK(fine);
        }
    }
    std::printf("V%zu%s: %zu quads at most\n", level + 1, pal ? " PAL" : "", most);
    CHECK(most > 60 && most < holo::kMostQuads && (level < 4 || particles.count > 0));
    art.clear();
    CHECK(art.quads().empty());
}

}  // namespace

int main() {
    for (const bool pal : {false, true}) {
        life(pal), hits(pal), drains(pal), answers(pal);
        for (std::size_t level = 0; level < holo::kLevels; ++level) looks(level, pal);
    }
    rides(), side(), gate();
    const std::vector<EffectPicture> own = holo::own_pictures();
    CHECK(own.size() == holo::kArts && std::all_of(own.begin(), own.end(), [](const EffectPicture& p) { return p.valid(); }));
    // The walls' light is there, and turns.
    CHECK(own[holo::kFirstWall].pixels != own[holo::kFirstWall + 1].pixels && own[holo::kFirstWall + 6].pixels != own[holo::kFirstWall + 9].pixels);
    for (std::size_t i = holo::kFirstWall; i < own.size(); ++i) CHECK(*std::max_element(own[i].pixels.begin(), own[i].pixels.end()) > 30);
    return report();
}
