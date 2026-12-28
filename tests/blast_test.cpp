// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3's explosion: how many of each particle it makes, when, and how big.
#include "check.hpp"

#include <cmath>
#include <vector>

#include "shared/blast.hpp"

using namespace rac3;

namespace {
struct Counted final : Particles {
    std::vector<Fade> fades;
    std::vector<Flame> flames;
    std::vector<Dome> domes;
    std::vector<Puff> puffs;
    std::vector<Glare> glares;
    std::vector<Debris> pieces;
    void add(const Ember&) override {}
    void add(const Fade& f) override { fades.push_back(f); }
    void add(const Flame& f) override { flames.push_back(f); }
    void add(const Flare&) override {}
    void add(const Streak&) override {}
    void add(const Dome& d) override { domes.push_back(d); }
    void add(const Puff& p) override { puffs.push_back(p); }
    void add(const Glare& g) override { glares.push_back(g); }
    void add(const Debris& d) override { pieces.push_back(d); }
};
}  // namespace

int main() {
    Counted seen;
    Blasts blasts(seen);
    Blast b;
    b.at = {100.0f, 100.0f, 50.0f};
    b.sparks = 25, b.sparks2 = 20, b.sparks3 = 20, b.smoke = 20, b.glares = 45, b.debris = 2;
    b.scale = 0.6f;
    b.dome = b.flash = b.ground_burst = true;
    b.surface = {100.0f, 100.0f, 49.9f}, b.normal = {0.0f, 0.0f, 1024.0f};
    const Vec eye = {120.0f, 100.0f, 52.0f};
    blasts.add(b, eye);
    CHECK(seen.fades.size() == 6 && std::fabs(seen.fades[0].size - 1.8f) < 1e-5f && std::fabs(seen.fades[0].size_end - 2.7f) < 1e-5f);
    CHECK(seen.fades[1].colour == 0x63F7 && seen.fades[5].picture.entry == 6);
    CHECK(seen.flames.size() == 25 * 2 + 20 + 20);
    for (const Flame& f : seen.flames) {
        // Towards the eye's side, and never down.
        CHECK(f.velocity.x > 0.0f && f.velocity.z >= 0.0f && std::hypot(f.velocity.x, f.velocity.y) < 7.21f);
    }
    CHECK(seen.flames[1].colour == 0x20FF && seen.flames[1].opacity == 0x30 && seen.flames[1].size > 5.9f * seen.flames[0].size);
    CHECK(seen.domes.size() == 1 && seen.domes[0].red == 0xFF && seen.domes[0].blue == 0 && seen.domes[0].opacity == 0x28);

    const std::size_t at_once = seen.flames.size();
    blasts.tick(eye);
    CHECK(blasts.flash() == 0.5f && seen.glares.empty());
    blasts.tick(eye);
    CHECK(blasts.flash() == 0.5f && seen.glares.size() == 45 && seen.puffs.empty());
    for (const Glare& g : seen.glares) CHECK(length(g.velocity) > 8.99f && length(g.velocity) < 12.01f);
    blasts.tick(eye);
    CHECK(blasts.flash() == 0.0f && seen.puffs.size() == 20 && seen.pieces.empty());
    blasts.tick(eye);
    CHECK(seen.pieces.size() == 2 && seen.pieces[0].velocity.z > 0.0f && seen.flames.size() == at_once);
    blasts.tick(eye);
    CHECK(seen.flames.size() == at_once);
    blasts.tick(eye);
    CHECK(seen.flames.size() == at_once + 100);
    for (std::size_t i = at_once; i < seen.flames.size(); ++i) {
        const Flame& f = seen.flames[i];
        CHECK(std::fabs(f.velocity.z) < 1e-3f && std::fabs(length(f.velocity) - 9.0f) < 1e-3f && std::fabs(f.at.z - 49.95f) < 1e-3f);
    }
    for (int i = 0; i < 20; ++i) blasts.tick(eye);
    CHECK(seen.flames.size() == at_once + 100 && seen.glares.size() == 45 && seen.puffs.size() == 20);

    // One with nothing asked for but its flames, too far for the flash, and one forgotten with its level.
    Counted small;
    Blasts others(small);
    Blast plain;
    plain.at = {500.0f, 100.0f, 50.0f};
    plain.flash = plain.spark_ring = true;
    others.add(plain, eye);
    others.tick(eye);
    CHECK(others.flash() == 0.0f && small.fades.size() == 6 && small.flames.empty() && small.domes.empty());
    others.clear();
    for (int i = 0; i < 10; ++i) others.tick(eye);
    CHECK(small.flames.empty());
    return report();
}
