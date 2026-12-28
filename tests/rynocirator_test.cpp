// SPDX-License-Identifier: GPL-3.0-or-later
// The RYNOCIRATOR's strike: when it comes, and its one set of rays.
#include "check.hpp"

#include <cmath>

#include "weapons/ry3no/rynocirator.hpp"

using rac3::Vec;
using rac3::ry3no::Strike;
using rac3::ry3no::Strikes;

int main() {
    const Vec eye = {0, 0, 10}, place = {10, 0, 10};
    for (const int rate : {50, 60}) {
        const float seconds = 1.0f / static_cast<float>(rate);
        const int unseen = rate == 60 ? 30 : 25, build = rate == 60 ? 64 : 53;
        Strikes strikes;
        strikes.start(place, 7, 500, 0);
        int due = 0, seen_from = 0, seen = 0;
        float flash = 0.0f;
        for (int tick = 1; tick <= 200; ++tick) {
            strikes.tick(seconds, eye, [&](const Strike& s) {
                CHECK(due == 0 && s.weapon == 7 && s.damage == 500);
                due = tick;
            });
            if (strikes.rays().empty()) {
                CHECK(strikes.flash() == 0.0f);
                continue;
            }
            CHECK(strikes.flash() >= flash);  // whiter and whiter
            flash = strikes.flash();
            if (seen_from == 0) seen_from = tick;
            ++seen;
            CHECK(strikes.rays().size() == 24);
            for (const rac3::ry3no::Ray& r : strikes.rays()) {
                CHECK(std::fabs(rac3::length(r.along) - 1) < 1e-3f);
                CHECK(std::fabs(rac3::dot(r.along, r.axis)) < 1e-3f);
            }
            CHECK(std::fabs(strikes.ray_length() - (4 + 0.06f * static_cast<float>(seen))) < 1e-3f);
        }
        CHECK(flash == 1.0f);
        // One tick to appear, the unseen ones, the rays' ones, and then it strikes.
        CHECK(seen_from == unseen + 2 && seen == build && due == unseen + build + 2);
        CHECK(strikes.empty() && strikes.rays().empty());

        // Fired again as fast as V5 can: the second is there before the first strikes, so it has no rays.
        strikes.start(place, 7, 500, 0);
        strikes.start({50, 0, 0}, 7, 500, 1.3f);
        due = 0;
        int without = 0;
        for (int tick = 1; tick <= 300; ++tick) {
            strikes.tick(seconds, eye, [&](const Strike&) { ++due; });
            CHECK(strikes.rays().empty() || strikes.rays_from().x == 10);
            without += due == 1 && !strikes.empty() && strikes.rays().empty();
        }
        CHECK(due == 2 && without > build);
        // Three in a row: whichever rays show, they are never those of one still unseen.
        for (int i = 0; i < 3; ++i) strikes.start({10.0f * static_cast<float>(i), 0, 0}, 7, 500, 1.3f * static_cast<float>(i));
        for (int tick = 1; tick <= 400; ++tick) {
            strikes.tick(seconds, eye, [](const Strike&) {});
            const float now = seconds * static_cast<float>(tick);
            if (!strikes.rays().empty() && strikes.rays_from().x == 20) CHECK(now > 2.6f + 0.5f);
        }
        CHECK(strikes.empty());
        // A level load drops it.
        strikes.start(place, 7, 500, 0);
        strikes.clear();
        CHECK(strikes.empty());
    }
    return report();
}
