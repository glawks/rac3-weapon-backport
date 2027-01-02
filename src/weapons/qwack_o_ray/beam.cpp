// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/qwack_o_ray/beam.hpp"

#include <algorithm>
#include <cmath>

#include "weapons/qwack_o_ray/ray.hpp"

namespace rac3::qwack_o_ray {

namespace {
constexpr float kDegree = 0.017453292f;
constexpr float kClose = 2.5f, kCloseHigh = 2.0f, kCloseSide = 60.0f * kDegree;
constexpr float kCone = 30.0f * kDegree;
constexpr int kLock = 30, kLookWait = 40;

bool same(Target a, Target b) { return a && a.slot == b.slot && a.identity == b.identity; }
float angle_between(Vec a, Vec b) { return std::acos(std::clamp(dot(a, b), -1.0f, 1.0f)); }
}  // namespace

const Pick* choose(Vec from, Vec aim, Vec faces, const std::vector<Pick>& all, Target on, const std::function<bool(const Pick&)>& sees) {
    for (const Pick& p : all) {
        const Vec flat = {p.place.x - from.x, p.place.y - from.y, 0.0f};
        if (length(p.aim - from) < kClose && std::fabs(p.aim.z - from.z) < kCloseHigh &&
            angle_between(unit(flat, faces), unit({faces.x, faces.y, 0.0f})) < kCloseSide && sees(p)) {
            return &p;
        }
    }
    const Pick* best = nullptr;
    float least = kRange;
    for (const Pick& p : all) {
        const float far = length(p.aim - from);
        const bool kept = same(on, p.target);
        if (far > (kept ? kRange : least)) continue;
        float angle = angle_between(unit(p.aim - from, aim), aim);
        // A wide one counts from its edge.
        if (angle > kCone && p.radius < far) angle = std::max(0.0f, angle - std::asin(p.radius / far));
        if (angle >= kCone || !sees(p)) continue;
        if (kept) return &p;
        best = &p, least = far;
    }
    return best;
}

void Beam::tick(const Trigger& t, const Balance& balance, Game& game) {
    if (!game.aiming()) {
        m_looks = m_pace.ticks(kLookWait);
    } else if (m_looks > 0) {
        --m_looks;
    }
    if (!t.held || !game.may_fire() || (game.aiming() && m_looks > 0)) {
        put_away();
        return;
    }
    if (m_locked > 0) --m_locked;
    if (m_on && !game.alive(m_on)) m_on = {}, m_locked = 0;
    Pick best;
    const bool any = game.pick(m_on, best);
    float left = 1.0f;
    if (any || m_locked > 0) {
        if (any && !same(m_on, best.target) && m_locked == 0) {
            m_on = best.target;
            m_full = std::max(best.full, best.health), m_left = m_full <= 1.0f ? 0.0f : best.health;
            m_locked = m_pace.ticks(kLock);
        }
        m_left = std::max(0.0f, m_left - m_pace.a_tick(balance.damage[t.level]));
        left = m_full > 0.0f ? std::min(1.0f, m_left / m_full) : 0.0f;
    }
    if (m_on && m_left <= 0.0f) {
        const Target over = m_on;
        m_on = {};
        game.turn_into_a_duck(over, t.level);
    }
    game.shine(m_on, left, t.level);
}

}  // namespace rac3::qwack_o_ray
