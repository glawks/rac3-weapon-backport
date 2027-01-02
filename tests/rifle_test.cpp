// SPDX-License-Identifier: GPL-3.0-or-later
// The Flux Rifle's shots, its beam through the scope, the scope, and how all of it looks, on both kinds of disc.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "weapons/flux_rifle/balance_rac3.hpp"
#include "weapons/flux_rifle/looks.hpp"
#include "weapons/flux_rifle/rifle.hpp"
#include "weapons/flux_rifle/scope.hpp"

using namespace rac3;
using namespace rac3::flux_rifle;

namespace {

struct Counts final : Particles {
    int glares = 0, sparks = 0, domes = 0, all = 0;
    void add(const Glare& g) override {
        ++glares;
        CHECK(std::isfinite(length(g.velocity)));
    }
    void add(const Spark&) override { ++sparks, ++all; }
    void add(const Dome&) override { ++domes, ++all; }
    void add(const Ember&) override { ++all; }
    void add(const Fade&) override { ++all; }
    void add(const Flame&) override { ++all; }
    void add(const Flare&) override { ++all; }
    void add(const Streak&) override { ++all; }
};

struct Hurt {
    int slot, tick;
    bool blast;
    float damage;
};

// Everyone is a ball of radius 0.5. There may be a wall across, at an x.
struct Range final : Field {
    struct Foe {
        Vec at;
        bool solid = true;  // can be hurt
    };
    std::vector<Foe> foes;
    std::vector<Hurt> hurts;
    float wall_at = 1e9f;
    int ammo = 50, now = 0, shots = 0;

    bool shot(Vec from, Vec to, Target ignored, Contact& c) override {
        const Vec way = to - from;
        float best = 2.0f;
        for (std::size_t i = 0; i < foes.size(); ++i) {
            if (static_cast<int>(i) == ignored.slot) continue;
            const float part = dot(foes[i].at - from, way) / dot(way, way) - 0.5f / length(way);
            if (part < 0.0f || part > 1.0f || part >= best || length(from + way * part - foes[i].at) > 0.9f) continue;
            best = part, c = {from + way * part, static_cast<int>(i), unit(from - to)};
        }
        const float wall = (wall_at - from.x) / way.x;
        if (wall > 0.0f && wall < std::min(best, 1.0f)) best = wall, c = {from + way * wall, -1, {-1, 0, 0}};
        return best <= 1.0f;
    }
    std::vector<Body> bodies() override {
        std::vector<Body> all;
        for (std::size_t i = 0; i < foes.size(); ++i) {
            if (foes[i].solid) all.push_back({static_cast<int>(i), foes[i].at, 0.5f, true, false});
        }
        return all;
    }
    std::uint32_t identity(int slot) override { return static_cast<std::uint32_t>(slot) + 1; }
    bool stops(int slot) override { return foes[static_cast<std::size_t>(slot)].solid; }
    void hurt(const Body& victim, bool blast, float damage, Vec, Vec push) override {
        CHECK(std::fabs(length(push) - 1.0f) < 0.01f);
        hurts.push_back({victim.slot, now, blast, damage});
    }
    bool spend() override { return ammo > 0 && ammo-- > 0; }
    void noise(Noise n) override { shots += n == Noise::Shot; }

    float taken(int slot) const {
        float sum = 0.0f;
        for (const Hurt& h : hurts) sum += h.slot == slot ? h.damage : 0.0f;
        return sum;
    }
};

const Vec kEye = {500, 500, 100};

Stance held(bool scoped) {
    if (scoped) return {kEye + Vec{0.1f, 0, -0.2f}, kEye, unit(Vec{128, 0, 0.2f}), true, kEye, {1, 0, 0}};
    return {kEye, kEye - Vec{1, 0, 0}, {1, 0, 0}, false, kEye, {1, 0, 0}};
}

// One shot, and what becomes of it. Returns the ticks from the press to it.
int fire(Rifle& rifle, Range& range, bool scoped, std::size_t level, int after = 90, Looks* looks = nullptr, Blasts* blasts = nullptr,
         Counts* counts = nullptr, std::size_t* most = nullptr) {
    int shot_at = -1;
    for (int i = -60; i < after; ++i) {
        range.now = i;
        const int before = range.shots;
        rifle.tick({i == 0, true, range.ammo, level}, held(scoped), kRac3Balance, range);
        if (range.shots > before) shot_at = i;
        rifle.step(range);
        if (looks != nullptr) {
            const Eye eye = scoped ? Eye{kEye, {1, 0, 0}, {0, 0, 1}} : Eye{kEye + Vec{-6, 1, 2}, unit(Vec{6, -1, -1}), unit(Vec{1, 0, 6})};
            blasts->tick(eye.at);
            looks->tick(rifle, scoped, eye, *counts, *blasts);
            *most = std::max(*most, looks->quads().size());
            CHECK(looks->quads().size() <= kMostQuads);
            for (const Quad& q : looks->quads()) {
                CHECK(q.picture >= 0 && q.picture < static_cast<int>(kArts) && !q.hides);
                for (const Quad::Corner& c : q.corners) CHECK(std::isfinite(length(c.at)) && std::isfinite(c.uv.u) && std::isfinite(c.uv.v));
            }
        }
        rifle.done();
    }
    return shot_at;
}

}  // namespace

int main() {
    for (const bool pal : {false, true}) {
        // From the hip: the first one in its way, once, and nobody further on or beside him.
        for (std::size_t level = 0; level < kLevels; ++level) {
            Rifle rifle(pal);
            Range range;
            range.foes = {{kEye + Vec{20, 0.2f, 0}}, {kEye + Vec{24, 0, 0}}, {kEye + Vec{20, 3, 0}}};
            const int at = fire(rifle, range, false, level);
            CHECK(at == 2 && range.shots == 1 && range.ammo == 49);
            CHECK(range.hurts.size() == 1 && range.hurts[0].slot == 0 && range.hurts[0].damage == kRac3Balance.damage[level] && !range.hurts[0].blast);
            CHECK(range.hurts[0].tick - at == (pal ? 2 : 2));  // 400 a second
            CHECK(rifle.shots().empty() && rifle.beams().empty());
        }
        // Someone at the muzzle, and through what cannot be hurt.
        {
            Rifle rifle(pal);
            Range range;
            range.foes = {{kEye + Vec{15, 0, 0}, false}, {kEye + Vec{60, 0, 0}}, {kEye + Vec{0, 1.9f, 0}}};
            fire(rifle, range, false, 0);
            CHECK(range.taken(1) == 15.0f && range.taken(2) == 15.0f);
        }
        // No further than 128, and not through a wall.
        {
            Rifle rifle(pal);
            Range range;
            range.foes = {{kEye + Vec{150, 0, 0}}};
            fire(rifle, range, false, 0);
            CHECK(range.hurts.empty());
            range.foes = {{kEye + Vec{60, 0, 0}}}, range.wall_at = 540.0f;
            fire(rifle, range, true, 4);
            CHECK(range.hurts.empty());
        }
        // Through the scope the shot and the beam both hurt the first one, a tick apart or more, and the beam goes on to
        // the one behind him from V2 on.
        for (std::size_t level = 0; level < kLevels; ++level) {
            for (const float far : {5.0f, 20.0f, 45.0f}) {
                Rifle rifle(pal);
                Range range;
                range.foes = {{kEye + Vec{far, 0, 0}}, {kEye + Vec{far + 4, 0, 0}}, {kEye + Vec{far + 8, 0, 0}}};
                CHECK(fire(rifle, range, true, level) == 1);
                const float damage = kRac3Balance.damage[level];
                CHECK(range.taken(0) == 2.0f * damage && range.taken(2) == 0.0f);
                // In the same tick's way only.
                const bool same = std::floor(far / kBeamSpeed) == std::floor((far + 4) / kBeamSpeed);
                if (same) CHECK(range.taken(1) == (level == 0 ? 0.0f : damage));
                CHECK(std::any_of(range.hurts.begin(), range.hurts.end(), [](const Hurt& h) { return h.blast; }) == (level >= 3));
                for (const Hurt& a : range.hurts) {
                    for (const Hurt& b : range.hurts) CHECK(&a == &b || a.slot != b.slot || a.tick != b.tick);
                }
            }
        }
        // V4's beam blows up.
        for (const std::size_t level : {std::size_t{2}, std::size_t{3}}) {
            Rifle rifle(pal);
            Range range;
            range.foes = {{kEye + Vec{20, 0, 0}}, {kEye + Vec{20, 2.5f, 0}}};
            fire(rifle, range, true, level);
            CHECK(range.taken(1) == (level == 3 ? 80.0f : 0.0f));
        }

        // The scope: a quarter of the way in, then as far as the level goes, and only while it is ready.
        for (const std::size_t level : {std::size_t{0}, std::size_t{2}}) {
            Scope scope;
            scope.tick(false, true, false, false, level);
            CHECK(std::fabs(scope.width() - 0.75f) < 1e-4f && !scope.on());
            scope.tick(true, false, true, false, level);
            CHECK(std::fabs(scope.width() - 0.75f) < 1e-4f && scope.moves() == Scope::Moves::No);
            for (int i = 0; i < 200; ++i) scope.tick(true, true, true, false, level);
            CHECK(scope.across() == (level == 0 ? 20.0f : 10.0f) * Scope::kDegree && scope.width() == 0.0f && scope.moves() == Scope::Moves::No);
            scope.tick(true, true, false, true, level);
            CHECK(scope.moves() == Scope::Moves::Out);
            for (int i = 0; i < 200; ++i) scope.tick(true, true, false, true, level);
            CHECK(scope.across() == Scope::kWidest && scope.width() == 1.0f);
        }
        EnemyMark mark(pal);
        int shown = 0;
        for (int i = 0; i < (pal ? 260 : 310); ++i) mark.tick(true), shown += mark.shown(true);
        CHECK(shown == (pal ? 130 : 160) && !mark.shown(false));

        // How it looks.
        for (const bool scoped : {false, true}) {
            for (std::size_t level = 0; level < kLevels; ++level) {
                Rifle rifle(pal);
                Looks looks(rifle.pace());
                Counts counts;
                Blasts blasts(counts);
                Range range;
                range.wall_at = 600.0f;
                std::size_t most = 0;
                fire(rifle, range, scoped, level, 200, &looks, &blasts, &counts, &most);
                CHECK(most > 50 && looks.quads().empty());
                CHECK(counts.glares == (level == 0 ? 10 : 2) + (level >= 3 ? 50 : 0));
                CHECK((counts.all > 0) == (level > 0) && (counts.domes > 0) == (level > 0));
                if (!pal) std::printf("V%zu%s: up to %zu quads\n", level + 1, scoped ? " scoped" : "", most);
                looks.clear();
            }
        }
    }
    for (const EffectPicture& p : own_pictures()) CHECK(p.valid());
    for (const EffectPicture& p : own_lenses()) CHECK(p.valid());
    CHECK(own_pictures().size() == kArts && own_lenses().size() == kLenses);
    return report();
}
