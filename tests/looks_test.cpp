// SPDX-License-Identifier: GPL-3.0-or-later
// What the Rift Inducer's shots and holes are drawn with: this mod's own pictures, the quads and the particles.
#include "check.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <vector>

#include "weapons/rift_inducer/looks.hpp"

using namespace rac3;
using namespace rac3::rift_inducer;

namespace {

struct Count final : Particles {
    int embers = 0, fades = 0, flames = 0, streaks = 0, sparks = 0, others = 0, chips = 0;
    std::vector<Flame> last;
    void add(const Ember&) override { ++embers; }
    void add(const Fade&) override { ++fades; }
    void add(const Flame& f) override {
        ++flames;
        chips += f.picture.kind == 0x61;
        last.push_back(f);
    }
    void add(const Flare&) override { ++others; }
    void add(const Streak&) override { ++streaks; }
    void add(const Spark&) override { ++sparks; }
    void add(const Dome&) override { ++others; }
};

struct Plain final : World {
    float floor = -1000.0f;
    bool shot(Vec from, Vec to, Contact& c) override {
        if (from.z < floor || to.z > floor) return false;
        c.point = from + (to - from) * ((from.z - floor) / (from.z - to.z));
        c.normal = {0, 0, 1};
        return true;
    }
    bool ground(Vec, Vec, Vec&) override { return false; }
    bool find(Target, Vec&, Vec&) override { return false; }
};

// Looking along x from the origin.
const Eye kEye = {{0, 0, 0}, {1, 0, 0}, {0, 0, 1}};
Uv screen(Vec p) { return {0.5f - p.y / p.x * 0.5f, 0.5f - p.z / p.x * 0.5f}; }

int quads_of(const Quads& all, int picture) {
    return static_cast<int>(std::count_if(all.begin(), all.end(), [&](const Quad& q) { return q.picture == picture; }));
}
int quads_of(const Quads& all, Art art) { return quads_of(all, static_cast<int>(art)); }

float reach(const Quads& all, Art art, Vec at) {
    float most = 0.0f;
    for (const Quad& q : all) {
        if (q.picture != static_cast<int>(art)) continue;
        for (const auto& c : q.corners) most = std::max(most, length(c.at - at));
    }
    return most;
}

void check_pictures() {
    const auto all = own_pictures();
    CHECK(all.size() == kArts);
    for (const EffectPicture& p : all) {
        CHECK(p.valid());
        const EffectPicture again = EffectPicture::from_file(p.file());
        CHECK(again.width == p.width && again.height == p.height && again.palette == p.palette && again.pixels == p.pixels);
    }
    const auto at = [&](Art a, float u, float v) { return all[static_cast<std::size_t>(a)].opacity(u, v); };
    CHECK(at(Art::LensMask, 0.5f, 0.0f) < 0.02f && at(Art::LensMask, 0.5f, 1.0f) > 0.98f);
    CHECK(at(Art::Ring, 0.5f, 0.5f) < 0.02f && at(Art::Ring, 0.88f, 0.5f) > 0.9f && at(Art::Ring, 1.0f, 0.5f) < 0.05f);
    CHECK(at(Art::DiscMask, 0.5f, 0.5f) > 0.98f && at(Art::DiscMask, 0.99f, 0.5f) < 0.02f);
    bool refused = false;
    try {
        EffectPicture::from_file({'R', '3', 'E', 'P', 63, 63, 0});
    } catch (const std::runtime_error&) {
        refused = true;
    }
    CHECK(refused);
}

void check_shot(const Pace& pace) {
    Count dust;
    Looks looks(pace, dust);
    looks.use(own_pictures());
    Plain world;
    Rift r;
    r.id = 1;
    r.velocity = {0, 1.15f, 0};
    r.position = {12, 0, 0}, r.before = r.position - r.velocity;
    r.timer = 10;
    looks.begin(kEye, screen, 1.0f);
    looks.draw({r}, world);
    const Quads& q = looks.quads();
    CHECK(quads_of(q, Art::Spiral) == 3 && quads_of(q, Art::Swirl) == 1 && quads_of(q, Art::Glow) == 1);
    CHECK(quads_of(q, Art::Disc) >= 3 * 16 && quads_of(q, Quad::kBehind) == 0);
    CHECK(reach(q, Art::Disc, r.position) < 0.55f);
    CHECK(dust.embers == 11 && dust.flames == 3);
    for (const Flame& f : dust.last) CHECK(std::fabs(length(f.at - r.position) - 0.4f) < 0.01f);

    // Behind the eye and far off nothing is drawn.
    for (const Vec at : {Vec{-5, 0, 0}, Vec{100, 0, 0}}) {
        r.position = at;
        dust = Count{};
        looks.begin(kEye, screen, 1.0f);
        looks.draw({r}, world);
        CHECK(looks.quads().empty() && dust.embers == 0);
    }
}

void check_hole(const Pace& pace) {
    Count dust;
    Looks looks(pace, dust);
    looks.use(own_pictures());
    Plain world;
    world.floor = -2.0f;
    std::vector<Rift> rifts(1);
    Rift& r = rifts[0];
    r.id = 7;
    r.position = {12, 0, 0};
    r.state = Rift::State::Open;
    const auto tick = [&] {
        looks.begin(kEye, screen, 1.0f);
        looks.draw(rifts, world);
    };
    tick();
    CHECK(looks.quads().empty());  // it only opens
    tick();
    const Quads& q = looks.quads();
    CHECK(quads_of(q, Art::Beam) == 24 && quads_of(q, Art::Core) == 2 && quads_of(q, Art::Glow) == 2);
    CHECK(dust.flames - dust.chips == 4 + 5 + 5);
    CHECK(quads_of(q, Quad::kBehind) > 100);
    // RAC3's rays grow by 0.03 for each of them.
    CHECK(std::fabs(reach(q, Art::Beam, r.position) - 0.72f) < 0.02f);
    tick(), tick();
    CHECK(std::fabs(reach(q, Art::Beam, r.position) - 1.5f) < 0.02f);
    std::size_t most = 0;
    for (int i = 0; i < 300; ++i) {
        tick();
        most = std::max(most, q.size());
    }
    std::printf("an open hole takes up to %zu quads\n", most);
    CHECK(most < 1200);
    CHECK(dust.chips > 100 && dust.chips < 200);
    float widest = 0.0f;
    for (const Quad& one : q) {
        for (const auto& c : one.corners) {
            CHECK(std::isfinite(c.uv.u) && std::isfinite(c.uv.v) && std::isfinite(length(c.at)));
            if (one.picture == Quad::kBehind && c.at.x > 12.5f) {
                widest = std::max(widest, std::hypot(c.at.y, c.at.z));
                CHECK(std::fabs(c.uv.u - screen(c.at).u) < 0.08f && std::fabs(c.uv.v - screen(c.at).v) < 0.08f);
            } else if (one.picture == Quad::kBehind) {
                CHECK((c.colour >> 24) <= 0x5F);  // what lies nearer hides nothing drawn after it
            }
        }
    }
    CHECK(widest > 1.7f && widest < 1.85f);  // the lens, grown

    r.state = Rift::State::Closing;
    for (int i = 0; i < pace.closing - 1; ++i) tick();
    CHECK(reach(q, Art::Beam, r.position) == 0.0f && quads_of(q, Art::Core) == 2);
    rifts.clear();
    tick();
    CHECK(q.empty());

    dust = Count{};
    looks.swallowed({12, 0, 0});
    CHECK(dust.flames == 3);
    looks.muzzle({3, 1, -1}, {1, 0, 0}, {0, 0, 1}, {1, 0, 0});
    CHECK(quads_of(q, Art::Flame) == 2 && quads_of(q, Art::Star) == 2 && quads_of(q, Art::Halo) == 1);
    CHECK(dust.streaks == 25 && dust.fades == 24);
    looks.gun_glow({1, 0, 0}, 191.0f);
    CHECK(q.back().corners[0].colour == 0x1EBF0000u);
}

}  // namespace

int main() {
    check_pictures();
    for (const Pace& pace : {kPal, kNtsc}) {
        check_shot(pace);
        check_hole(pace);
    }
    return report();
}
