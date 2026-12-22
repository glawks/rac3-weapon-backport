// SPDX-License-Identifier: GPL-3.0-or-later
// Who a missile's end hurts, and how much.
#include "check.hpp"

#include <cmath>

#include "shared/damage.hpp"

using rac3::Vec;

namespace {

const rac3::Hit* find(const std::vector<rac3::Hit>& hits, int slot, std::uint32_t mask) {
    const rac3::Hit* found = nullptr;
    for (const rac3::Hit& h : hits) {
        if (h.slot != slot || h.mask != mask) continue;
        CHECK(found == nullptr);  // once
        found = &h;
    }
    return found;
}

}  // namespace

int main() {
    rac3::Missile m;
    m.forward = {1, 0, 0};
    m.warhead = {7, 300, 30, 4};
    const Vec at = {100, 100, 50};
    const std::vector<rac3::Body> bodies = {
        {1, {101, 100, 50}, 1},      // the one it met
        {2, {100, 104.9f, 50}, 1},   // its edge is in reach
        {3, {100, 105.1f, 50}, 1},   // just out of reach
        {4, {100, 100, 50}, 1},      // around the very point
        {5, {130, 100, 50}, 0},
    };

    // V1 on an enemy: the hit, then the splash on all in reach, the enemy among them.
    std::vector<rac3::Hit> hits = rac3::hits_of(m, {at, 1}, bodies);
    CHECK(hits.size() == 4);
    const rac3::Hit* direct = find(hits, 1, rac3::kDirectHit);
    CHECK(direct != nullptr && direct->damage == 300 && direct->direction.x > 0 && direct->direction.z > 0.8f);
    const rac3::Hit* near = find(hits, 2, rac3::kSplashHit);
    CHECK(near != nullptr && near->damage == 30 && near->direction.y > 0.5f && near->direction.z > 0.8f);
    CHECK(find(hits, 1, rac3::kSplashHit) != nullptr && find(hits, 3, rac3::kSplashHit) == nullptr);
    const rac3::Hit* centre = find(hits, 4, rac3::kSplashHit);
    CHECK(centre != nullptr && centre->direction.z == 1);  // straight up
    for (const rac3::Hit& h : hits) CHECK(std::fabs(rac3::length(h.direction) - 1) < 1e-4f);

    // On a wall: splash only.
    hits = rac3::hits_of(m, {at, -1}, bodies);
    CHECK(hits.size() == 3 && find(hits, 1, rac3::kDirectHit) == nullptr);

    // V2 on: no direct hit, the whole damage as splash, also to one whose sphere is elsewhere.
    m.warhead = {7, 0, 350, 4};
    hits = rac3::hits_of(m, {at, 5}, bodies);
    CHECK(hits.size() == 4 && find(hits, 5, rac3::kSplashHit) != nullptr);
    for (const rac3::Hit& h : hits) CHECK(h.damage == 350 && h.mask == rac3::kSplashHit);

    m.warhead = {};
    CHECK(rac3::hits_of(m, {at, 1}, bodies).empty());
    return report();
}
