// SPDX-License-Identifier: GPL-3.0-or-later
#include "shared/damage.hpp"

namespace rac3 {

namespace {
// Splash throws its victims 4 out and 6 up (ryno_missile_blast, func_L01_00384E68).
constexpr float kPushOut = 4.0f, kPushUp = 6.0f;
// A direct hit pushes along the flight, bent up by this much (ryno_missile_update).
constexpr float kDirectUp = 1.5f;
}  // namespace

std::vector<Hit> hits_of(const Missile& missile, const Contact& contact, const std::vector<Body>& bodies) {
    const Warhead& w = missile.warhead;
    std::vector<Hit> hits;
    if (contact.moby >= 0 && w.direct > 0.0f) {
        const Vec push = unit({missile.forward.x, missile.forward.y, kDirectUp}, {0.0f, 0.0f, 1.0f});
        hits.push_back({contact.moby, kDirectHit, w.direct, push});
    }
    if (w.splash <= 0.0f) return hits;
    // The one it ended on is in reach whatever its sphere says.
    const auto within = [&contact](const Body& b, float reach) {
        return b.slot == contact.moby || length(b.centre - contact.point) <= reach + b.radius;
    };
    bool any = false, other = false;
    for (const Body& b : bodies) {
        if (!within(b, w.radius)) continue;
        any = true;
        other = other || !b.enemy;
    }
    const bool blast = w.blast > 0.0f && (!any || other);
    for (const Body& b : bodies) {
        const bool reached = (w.blast <= 0.0f || b.enemy) && within(b, w.radius);
        if (!reached && !(blast && within(b, w.blast))) continue;
        const Vec away = b.centre - contact.point;
        const Vec out = unit({away.x, away.y, 0.0f}, {0.0f, 0.0f, 0.0f});
        hits.push_back({b.slot, kSplashHit, w.splash, unit(out * kPushOut + Vec{0.0f, 0.0f, kPushUp})});
    }
    return hits;
}

}  // namespace rac3
