// SPDX-License-Identifier: GPL-3.0-or-later
// The RY3NO's particles: how many of each, and RAC3's numbers in them.
#include "check.hpp"

#include <cmath>
#include <vector>

#include "weapons/ry3no/effects.hpp"

using namespace rac3;

namespace {
struct Seen final : Particles {
    std::vector<Ember> embers;
    std::vector<Fade> fades;
    std::vector<Flame> flames;
    std::vector<Flare> flares;
    std::vector<Streak> streaks;
    std::vector<Dome> domes;
    void add(const Ember& e) override { embers.push_back(e); }
    void add(const Fade& f) override { fades.push_back(f); }
    void add(const Flame& f) override { flames.push_back(f); }
    void add(const Flare& f) override { flares.push_back(f); }
    void add(const Streak& s) override { streaks.push_back(s); }
    void add(const Dome& d) override { domes.push_back(d); }
};
bool near(float a, float b) { return std::fabs(a - b) < 1e-3f; }
}  // namespace

int main() {
    const Vec at = {100, 100, 50}, eye = {90, 100, 52}, aim = {1, 0, 0};
    {
        Seen seen;
        ry3no::Effects effects(seen);
        effects.muzzle(0, at, aim, {});
        CHECK(seen.streaks.size() == 10 && seen.embers.size() == 10);
        for (const Streak& s : seen.streaks) {
            CHECK(near(length(s.head - s.tail), 0.75f) && near(dot(unit(s.velocity), aim), std::cos(0.349f)));
            CHECK(length(s.velocity) > 5.9f && length(s.velocity) < 18.1f);
        }
        for (const Ember& e : seen.embers) {
            CHECK(near(dot(unit(e.velocity), aim), std::cos(0.2094f)) && e.ticks == 10 && e.colour == 0x505070);
            CHECK(e.picture.kind == 0x5B && e.picture.entry == 1);
        }
        effects.muzzle(4, at, aim, {0, 10, 0});
        CHECK(seen.embers.back().picture.entry == 0 && seen.embers.back().velocity.y > 12.0f);
    }
    {
        Seen seen;
        ry3no::Effects effects(seen);
        // V1's flies 50/60 of a unit a tick, the later ones 40/60.
        effects.smoke(0, at, at + aim * (50.0f / 60.0f), 50.0f / 60.0f);
        CHECK(seen.embers.size() == 2 && near(seen.embers[1].at.x, 100.0f + 25.0f / 60.0f));
        CHECK(seen.embers[0].smoke && seen.embers[0].velocity.z < 0.0f && seen.embers[0].ticks >= 30);
        effects.smoke(0, at, at + aim, 1.0f);  // PAL
        CHECK(seen.embers.size() == 4);
        effects.smoke(1, at, at + aim, 40.0f / 60.0f);  // V2 has none
        CHECK(seen.embers.size() == 4);
        effects.smoke(2, at, at + aim, 40.0f / 60.0f);
        CHECK(seen.embers.size() == 5 && seen.embers.back().ticks <= 40);
        CHECK(seen.embers.back().colour == 0x204080 || seen.embers.back().colour == 0x4080FF);
        effects.smoke(4, at, at, 40.0f / 60.0f);  // did not move
        CHECK(std::isfinite(seen.embers.back().at.x));
    }
    {
        Seen seen;
        ry3no::Effects effects(seen);
        effects.blast(0, at, eye);
        CHECK(seen.fades.size() == 6 && seen.flames.size() == 14 && seen.domes.size() == 1 && seen.flares.empty());
        CHECK(near(seen.fades[0].size, 0.6f) && near(seen.fades[0].size_end, 0.9f));
        for (const Flame& f : seen.flames) {
            // Towards the side the camera is on, and up.
            CHECK(f.velocity.x < 0.0f && f.velocity.z >= 0.0f && f.velocity.z <= 2.4f && f.ticks >= 30 && f.ticks <= 50);
            CHECK(length(f.at - at) < 0.04f);
        }
        CHECK(seen.domes[0].blue == 255 && near(seen.domes[0].scale, 0.7f));
    }
    for (const float seconds : {1.0f / 50.0f, 1.0f / 60.0f}) {
        Seen seen;
        ry3no::Effects effects(seen);
        effects.blast(3, at, eye);
        CHECK(seen.embers.size() == 4 && seen.flares.size() == 3 && seen.fades.size() == 2 && seen.domes.empty());
        effects.tick(seconds);
        CHECK(seen.flares.size() == 3);
        effects.tick(seconds);
        effects.tick(seconds);
        CHECK(seen.flares.size() == 5);
        effects.tick(seconds);
        CHECK(seen.flares.size() == 5);
        effects.blast(3, at, eye);
        effects.clear();  // a level load
        for (int i = 0; i < 9; ++i) effects.tick(seconds);
        CHECK(seen.flares.size() == 8);
    }
    return report();
}
