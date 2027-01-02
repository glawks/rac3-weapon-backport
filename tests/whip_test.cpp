// SPDX-License-Identifier: GPL-3.0-or-later
// The Plasma Whip's rope, its throw, whom it strikes, its waves, and that its looks stay within their limits.
#include "check.hpp"

#include <cmath>
#include <map>
#include <vector>

#include "weapons/plasma_whip/balance_rac3.hpp"
#include "weapons/plasma_whip/looks.hpp"
#include "weapons/plasma_whip/whip.hpp"

using rac3::Body;
using rac3::Contact;
using rac3::Vec;
namespace whip = rac3::plasma_whip;

namespace {

struct NoParticles final : rac3::Particles {
    int all = 0;
    void add(const rac3::Ember&) override { ++all; }
    void add(const rac3::Fade&) override { ++all; }
    void add(const rac3::Flame&) override { ++all; }
    void add(const rac3::Flare&) override { ++all; }
    void add(const rac3::Streak&) override { ++all; }
    void add(const rac3::Dome&) override { ++all; }
};

// A floor at 100, a wall at x = `wall_at`, and balls.
struct FakeField final : whip::Field {
    float wall_at = 1000.0f;
    std::vector<Body> all;
    std::map<int, std::vector<float>> hits;
    std::map<int, int> last;
    int tick = 0, shortest = 1000;  // between two hits of one of them
    std::uint32_t kind = 0;

    bool shot(Vec from, Vec to, Contact& contact) override {
        for (const Body& b : all) {
            const Vec way = to - from;
            const float along = std::min(1.0f, std::max(0.0f, dot(b.centre - from, way) / dot(way, way)));
            if (length(from + way * along - b.centre) > b.radius) continue;
            contact = {from + way * along, b.slot, from - b.centre};
            return true;
        }
        if (to.z < 100.0f && from.z >= 100.0f) {
            contact = {to, -1, {0, 0, 1}};
            return true;
        }
        return false;
    }
    bool ground(Vec from, Vec to, Vec& at) override {
        if (from.z < 100.0f || to.z > 100.0f) return false;
        at = {from.x, from.y, 100.0f};
        return true;
    }
    bool floor(Vec above, float& height) override { return height = 100.0f, above.z > 100.0f && above.z < 104.0f; }
    bool wall(Vec from, Vec to) override { return (from.x < wall_at) != (to.x < wall_at); }
    std::vector<Body> bodies() override { return all; }
    std::uint32_t identity(int slot) override { return static_cast<std::uint32_t>(slot) + 7; }
    void hurt(const Body& victim, float damage, Vec, Vec push, std::uint32_t k) override {
        if (last.count(victim.slot) != 0) shortest = std::min(shortest, tick - last[victim.slot]);
        last[victim.slot] = tick;
        hits[victim.slot].push_back(damage), kind = k;
        CHECK(std::isfinite(length(push)));
    }
};

whip::Whip::Now at_rest() {
    whip::Whip::Now now;
    now.held = true;
    now.hand = {{500, 500, 101.2f}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    now.chest = {500, 500, 101}, now.forward = {1, 0, 0};
    return now;
}

bool sound(const whip::Rope& rope) {
    for (const whip::Link& l : rope.links()) {
        if (!std::isfinite(length(l.at)) || std::fabs(length(l.along) - 1.0f) > 1e-3f || l.at.z < 99.0f) return false;
    }
    return true;
}

}  // namespace

int main() {
    const whip::Balance& b = whip::kRac3Balance;
    for (const bool pal : {false, true}) {
        const whip::Pace pace{pal};
        // At rest it hangs off the hand as it is, and reaches some three and a half units.
        whip::Whip w(pal);
        FakeField f;
        f.all = {{3, {503, 500, 101}, 0.5f, true}, {4, {502, 500, 101}, 0.5f, false, false}};
        for (int i = 0; i < 120; ++i) w.step(at_rest(), b, f);
        CHECK(sound(w.rope()) && !w.rope().busy() && f.hits.empty());
        const float reach = length(w.rope().links()[8].at - w.rope().start());
        CHECK(reach > 3.0f && reach < 3.8f);

        // A swing from one side to the other: everybody in its way, nobody before its seventh tick, and nobody
        // again before it has been off them for ten.
        f.all = {{3, {504, 500, 101}, 0.8f, true}, {4, {502.5f, 502, 101}, 0.8f, true}, {5, {488, 500, 101}, 0.8f, true}, {6, {503, 501, 101}, 0.4f, false, true}};
        float longest = 0.0f;
        for (int i = 1; i <= pace.ticks(30); ++i) {
            whip::Whip::Now now = at_rest();
            const float turn = -1.6f + 3.2f * static_cast<float>(i) / static_cast<float>(pace.ticks(30));
            now.hand.x = {std::cos(turn), std::sin(turn), 0}, now.hand.y = {-std::sin(turn), std::cos(turn), 0};
            now.stance.state = whip::kCombo, now.stance.timer = i;
            f.tick = i;
            w.step(now, b, f);
            CHECK(sound(w.rope()) && (i >= pace.ticks(7) || f.hits.empty()));
            longest = std::max(longest, length(w.rope().links()[8].at - w.rope().start()));
        }
        CHECK(longest > 4.0f && longest < 11.0f);
        CHECK(f.hits[3].size() == 1 && f.hits[3][0] == 2.0f && !f.hits[4].empty() && f.hits[5].empty() && !f.hits[6].empty() && f.kind == 0x110000 && f.shortest >= pace.ticks(10));

        // Thrown, it goes out some eight units and comes back.
        whip::Flight flight(pace);
        struct Open final : whip::Flight::Level {
            float wall_at = 1000.0f;
            bool floor(Vec, float&) override { return false; }
            bool wall(Vec from, Vec to) override { return (from.x < wall_at) != (to.x < wall_at); }
        } level;
        for (const float wall : {1000.0f, 503.0f}) {
            level.wall_at = wall;
            flight.start({500, 500, 101}, {1, 0, 0});
            float far = 0.0f;
            int ticks = 0;
            for (; ticks < 600 && flight.tick({500, 500, 101}, level); ++ticks) far = std::max(far, flight.grip().at.x - 500.0f);
            CHECK(!flight.away() && ticks < pace.ticks(200));
            CHECK(wall < 999.0f ? far >= 3.0f && far < 3.5f : far > 6.5f && far < 9.5f);
            if (wall > 999.0f) CHECK(ticks > pace.ticks(50));
        }

        // V4's slam sends a wave along the ground, which does half. V3's does not.
        for (const std::size_t at : {std::size_t{2}, std::size_t{3}}) {
            whip::Whip s(pal);
            FakeField g;
            g.all = {{3, {512, 500, 100.5f}, 0.5f, true}, {4, {490, 500, 100.5f}, 0.5f, true}};
            int breaks = 0;
            for (int i = 1; i <= 100; ++i) {
                whip::Whip::Now now = at_rest();
                now.level = at;
                if (i <= pace.ticks(45)) now.stance.state = whip::kSlam, now.stance.timer = i;
                s.step(now, b, g);
                breaks += static_cast<int>(s.eruptions().size());
            }
            CHECK(breaks == (at == 2 ? 0 : pal ? 8 : 10) || (at == 3 && breaks >= 8 && breaks <= 11));
            CHECK(at == 2 ? g.hits.empty() : !g.hits[3].empty() && g.hits[3][0] == 2.5f && g.hits[4].empty() && g.kind == 0x210000);
        }

        // V5's swings each send one that flies some twenty units and does all of it.
        whip::Whip v(pal);
        FakeField h;
        h.all = {{3, {515, 500, 101}, 1.0f, true}};
        std::size_t most = 0;
        for (int i = 1; i <= 120; ++i) {
            whip::Whip::Now now = at_rest();
            now.level = 4;
            if (i <= pace.ticks(40)) now.stance.state = whip::kCombo, now.stance.timer = i;
            v.step(now, b, h);
            most = std::max(most, v.cuts().all().size());
            for (const whip::CuttingWave& c : v.cuts().all()) CHECK(c.at.x > 500.5f && c.at.x < 522.0f && std::fabs(length(c.points()[0] - c.points()[6]) - 4.8f) < 0.01f);
        }
        CHECK(most == 1 && v.cuts().all().empty() && h.hits[3].size() == 1 && h.hits[3][0] == 7.0f);

        // Its looks, at every level and in every use.
        NoParticles particles;
        rac3::Blasts blasts(particles);
        whip::Looks looks(pace);
        whip::Whip l(pal);
        FakeField k;
        k.all = {{3, {503, 500, 101}, 1.0f, true}};
        std::size_t quads = 0;
        for (int i = 0; i < 1500; ++i) {
            whip::Whip::Now now = at_rest();
            now.level = static_cast<std::size_t>(i / 300);
            const int at = i % 300;
            if (at >= 60 && at < 90) now.stance.state = whip::kCombo, now.stance.timer = at - 60;
            if (at >= 100 && at < 150) now.stance.state = whip::kSlam, now.stance.timer = at - 100;
            if (at == 180) l.toss({1, 0, 0});
            l.step(now, b, k);
            looks.start({{494, 500, 103}, unit(Vec{1, 0, -0.2f}), unit(Vec{0.2f, 0, 1})});
            looks.whip(l, now.level, true);
            looks.cuts(l.cuts().all());
            looks.eruptions(l.eruptions(), blasts);
            looks.finish();
            quads = std::max(quads, looks.quads().size());
            for (const rac3::Quad& q : looks.quads()) {
                for (const auto& c : q.corners) CHECK(std::isfinite(c.at.x + c.at.y + c.at.z + c.uv.u + c.uv.v));
                CHECK(q.picture >= 0 && q.picture < static_cast<int>(whip::kArts));
            }
        }
        std::printf("most quads: %zu\n", quads);
        CHECK(quads > 100 && quads <= whip::kMostQuads && particles.all > 0);
        looks.clear();
        looks.start({{494, 500, 103}, {1, 0, 0}, {0, 0, 1}});
        looks.finish();
        CHECK(looks.quads().empty());
    }
    return report();
}
