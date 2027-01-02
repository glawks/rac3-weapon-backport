// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/suck_cannon/vortex.hpp"

#include <algorithm>
#include <cmath>

namespace rac3::suck_cannon {

namespace {
constexpr float kPi = 3.1415927f, kDegree = 0.017453292f, kTurn = 2.0f * kPi / 256.0f;
constexpr std::size_t kMostRiders = 200;
constexpr int kNewRiders = 5, kFull = 0x20;
}  // namespace

void Vortex::clear() {
    m_open = false;
    m_strength.fill(0);
    m_riders.clear();
}

void Vortex::suck(Vec muzzle, Vec forward, Vec up, std::size_t level, const Wall& wall) {
    if (!m_open) {
        m_open = true;
        m_strength.fill(0), m_rates.fill(0.0f);
        for (std::size_t i = 0; i < kRings; ++i) m_centres[i] = muzzle + forward * (kRingsApart * static_cast<float>(i));
        m_wander_angle = m_random.between(-kPi, kPi);
        m_wander_from = {}, m_wander_to = turned({0.0f, 0.0f, 0.1f}, {1.0f, 0.0f, 0.0f}, m_wander_angle);
        m_wander = 0, m_phase = 0.0f;
    }
    // It grows a ring every eight ticks. Where a wall is in its way the rings behind that fade.
    Vec hit;
    if (wall(muzzle, muzzle + forward * (kRingsApart * static_cast<float>(kRings)), hit)) {
        const Vec off = hit - muzzle;
        const auto last = std::min<std::size_t>(kRings, static_cast<std::size_t>(std::hypot(off.x, off.y) / kRingsApart));
        for (std::size_t i = last; i < kRings; ++i) m_strength[i] = std::max(0, std::min(m_strength[i], kFull) - 4);
        for (std::size_t i = last; i-- > 0;) m_strength[i] = (i + 1 < kRings ? m_strength[i + 1] : 0) + kFull;
    } else {
        m_strength[0] = std::min(m_strength[0] + 4, 0x10000);
        for (std::size_t i = 1; i < kRings; ++i) m_strength[i] = m_strength[i - 1] - kFull;
    }
    rings(muzzle, forward, up);
    ride(muzzle, level);
    drift();
}

void Vortex::rings(Vec muzzle, Vec forward, Vec up) {
    const Vec side = unit(cross(up, forward), {0.0f, 1.0f, 0.0f});
    const auto placed = [&](Vec v) { return forward * v.x + side * v.y + up * v.z; };
    const int round = m_pace.ticks(60);
    const float t = static_cast<float>(m_wander) / static_cast<float>(round);
    Vec step = forward * kRingsApart + placed(m_wander_from + (m_wander_to - m_wander_from) * t);
    if (++m_wander >= round) {
        m_wander_from = m_wander_to;
        m_wander_angle = std::remainder(m_wander_angle + m_random.between(45.0f, 315.0f) * kDegree, 2.0f * kPi);
        m_wander_to = turned({0.0f, 0.0f, 0.1f}, {1.0f, 0.0f, 0.0f}, m_wander_angle);
        m_wander = 0;
    }
    m_phase = std::remainder(m_phase + 0.1f, 2.0f * kPi);

    const auto circle = [&](std::size_t ring, Vec along, float radius) {
        const Vec across = unit(cross(up, along), side), above = unit(cross(along, across), up);
        for (std::size_t k = 0; k < kRingPoints; ++k) {
            const float a = 2.0f * kPi * static_cast<float>(k) / static_cast<float>(kRingPoints);
            m_points[ring][k] = m_centres[ring] + (across * std::cos(a) + above * std::sin(a)) * radius;
        }
    };
    m_centres[0] = muzzle;
    circle(0, unit(step, forward), 0.1f);
    for (std::size_t i = 1; i < kRings; ++i) {
        // Each ring goes some of the way to where the last one's would have it, and stays less than 18 degrees behind.
        const Vec d = m_centres[i] - m_centres[i - 1], way = unit(d, unit(step, forward)), wanted = unit(step, forward);
        const float bend = std::acos(std::clamp(dot(way, wanted), -1.0f, 1.0f));
        float& rate = m_rates[i];
        rate = std::min(rate, bend);
        rate = std::clamp(rate + 0.06f * bend - 0.2f * rate, -bend, bend);
        const float turn = std::max(rate, bend - 18.0f * kDegree);
        const Vec axis = cross(way, wanted);
        Vec next = (length(axis) > 1e-5f ? turned(way, unit(axis), turn) : way) * kRingsApart;
        if (i >= 6) {
            // The last ones are slower still. RAC3 lets them trail this far and no further.
            const Vec old = d * std::min(1.0f, 2.0f / std::max(length(d), 1e-3f));
            next = next + (old - next) * (static_cast<float>(i) / 10.0f);
        }
        m_centres[i] = m_centres[i - 1] + next;
        circle(i, wanted, static_cast<float>(i) * 0.2f + 0.1f + std::sin(m_phase + static_cast<float>(i) * 0.7f) * 0.1f);
        step = unit(next, wanted) * kRingsApart;
    }
}

void Vortex::ride(Vec muzzle, std::size_t level) {
    const bool strong = level >= 2;
    std::size_t far = kRings - 1;
    while (far > 0 && m_strength[far] < kFull) --far;
    for (int n = 0; n < kNewRiders && far > 0 && m_riders.size() < kMostRiders; ++n) {
        Rider r;
        r.ring = far, r.at = m_centres[far];
        r.point = static_cast<std::size_t>(m_random.whole(0, static_cast<int>(kRingPoints) - 1));
        r.angle = m_random.between(-kPi, kPi);
        r.rubble = far >= 2 && m_random.whole(0, 9) == 0;
        if (r.rubble) {
            r.spin = static_cast<float>(m_random.whole(1, 6));
            r.size = strong ? m_random.between(0.13f, 0.25f) : m_random.between(0.09f, 0.21f);
            r.colour = strong ? 0x273538 : 0x7F7F7F;
            r.picture = strong ? m_random.whole(1, 3) : 0;
            r.covers = strong || m_random.whole(0, 3) == 0;
            r.strength = 47.0f;
            r.turns = m_random.between(0.2f, 0.5f), r.speed = m_random.between(0.5f, 0.9f);
        } else {
            r.spin = 6.0f;
            r.size = m_random.between(90000.0f, 270000.0f) / 210000.0f;
            r.colour = strong ? 0x406080 : 0x7F7F7F;
            r.covers = m_random.whole(0, 3) == 0;
            r.strength = 26.0f;
            r.turns = m_random.between(0.1f, 0.3f), r.speed = m_random.between(0.1f, 0.4f);
        }
        m_riders.push_back(r);
    }
    for (Rider& r : m_riders) {
        if (r.loose) continue;
        r.angle += r.spin * kTurn;
        r.left = 200;
        r.along += r.speed;
        float apart = length(m_centres[r.ring - 1] - m_centres[r.ring]);
        if (r.along > apart) {
            if (--r.ring == 0) continue;  // it is in
            r.along -= apart;
            apart = std::max(length(m_centres[r.ring - 1] - m_centres[r.ring]), 1e-3f);
        }
        const float t = std::min(r.along / std::max(apart, 1e-3f), 1.0f);
        if (r.ring == 2) r.left = 100;
        if (r.ring == 1) {
            r.left = std::max(60, static_cast<int>((1.0f - t) * 100.0f));
            r.at = r.at + unit(muzzle - r.at, {}) * std::min(r.speed, length(muzzle - r.at));
            r.size *= m_pace.pal ? 0.94f : 0.95f;
            continue;
        }
        const auto out = [&](std::size_t ring, std::size_t point) { return m_points[ring][point] - m_centres[ring]; };
        const auto at = [&](std::size_t point) { return out(r.ring, point) + (out(r.ring - 1, point) - out(r.ring, point)) * t; };
        const std::size_t next = (r.point + kRingPoints - 1) % kRingPoints;
        Vec off = at(r.point) + (at(next) - at(r.point)) * r.around;
        r.around += r.turns;
        if (r.around >= 1.0f) r.around -= 1.0f, r.point = next;
        if (r.rubble) off = off * 2.0f;
        r.at = m_centres[r.ring] + (m_centres[r.ring - 1] - m_centres[r.ring]) * t + off;
    }
}

// What rode in goes on a little, and out.
void Vortex::release() {
    if (m_open) {
        m_open = false;
        for (Rider& r : m_riders) {
            if (r.loose) continue;
            r.loose = true;
            const Vec in = m_centres[r.ring - 1] - m_centres[r.ring];
            const float apart = std::max(length(in), 1e-3f);
            const Vec off = r.at - (m_centres[r.ring] + in * (r.along / apart));
            r.drift = unit(off, {}) * 0.03f + in * (0.1f / apart);
            r.left = r.rubble ? 10 : 70;
        }
    }
    drift();
    for (int& s : m_strength) s = std::max(0, std::min(s, 2 * kFull) - 8);
}

void Vortex::drift() {
    for (Rider& r : m_riders) {
        if (!r.loose) continue;
        r.at = r.at + r.drift;
        r.angle += r.spin * kTurn;
        --r.left;
    }
    m_riders.erase(std::remove_if(m_riders.begin(), m_riders.end(), [](const Rider& r) { return r.ring == 0 || r.left <= 0; }), m_riders.end());
}

}  // namespace rac3::suck_cannon
