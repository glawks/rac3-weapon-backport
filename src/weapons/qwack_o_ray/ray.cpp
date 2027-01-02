// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/qwack_o_ray/ray.hpp"

#include <algorithm>
#include <cmath>

namespace rac3::qwack_o_ray {

namespace {
constexpr float kPi = 3.1415927f;
constexpr Vec kDown = {0.0f, 0.0f, -1.0f};
constexpr std::size_t kBendsFrom = 6;      // the points after this one turn to the enemy by themselves
constexpr float kNarrow = 0.05f, kWide = 1.234f;
constexpr float kTurns = 0.200713f, kTwist = 0.39968f, kSpiralNarrow = 0.01f, kSpiralWide = 0.5f;
constexpr int kPulseEvery = 45, kPulseLife = 60, kPulseFades = 30;
constexpr float kPulseSpeed = 8.0f, kPulseSmall = 0.1f, kPulseLarge = 1.5f, kPulseFade = 2.13333f;

Vec between(Vec from, Vec to, float t) { return from + (to - from) * t; }
}  // namespace

void Ray::shine(Vec from, Vec barrel, float reach, const Vec* target, bool strong, bool pal) {
    if (!m_on) {
        m_on = true;
        m_wait = 0;
        m_pulses = {};
        for (std::size_t i = 0; i < kRayPoints; ++i) m_points[i] = from + barrel * (m_step * static_cast<float>(i));
    }
    m_turn = std::remainder(m_turn + kTurns, 2.0f * kPi);
    Vec bend = barrel * m_step;
    m_step = reach / static_cast<float>(kRayPoints);
    m_points[0] = m_spirals[0][0] = m_spirals[1][0] = from;
    m_rings[0].fill(from);
    for (std::size_t i = 1; i < kRayPoints; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(kRayPoints);
        if (i > kBendsFrom && target != nullptr) bend = between(bend, unit(*target - m_points[i], barrel) * m_step, 0.2f);
        const Vec step = between(m_points[i] - m_points[i - 1], bend, 0.9f - 0.5f * t);
        const Vec way = unit(step, barrel);
        m_points[i] = m_points[i - 1] + way * m_step;

        const Vec out = unit(cross(way, kDown), {0.0f, 1.0f, 0.0f}), up = cross(out, way);
        const float wide = kNarrow + (kWide - kNarrow) * t;
        for (std::size_t j = 0; j < kTubeSides; ++j) {
            m_rings[i][j] = m_points[i] + turned(out, way, static_cast<float>(j) * 2.0f * kPi / static_cast<float>(kTubeSides)) * wide;
        }
        const float far = kSpiralNarrow + (kSpiralWide - kSpiralNarrow) * t, angle = m_turn + kTwist * static_cast<float>(i);
        const Vec y = out * (far * std::sin(angle)), z = up * (far * std::cos(angle));
        m_spirals[0][i] = m_points[i] + y + z;
        m_spirals[1][i] = m_points[i] + y - z;
    }
    if (--m_wait <= 0) {
        m_wait = kPulseEvery;
        for (Pulse& p : m_pulses) {
            if (p.on) continue;
            p = {true, kPulseLife, strong ? 96.0f : 64.0f, 0.0f, kPulseSmall, from, unit(m_points[1] - m_points[0], barrel)};
            break;
        }
    }
    const float moves = kPulseSpeed / (pal ? 50.0f : 60.0f);
    for (Pulse& p : m_pulses) {
        if (!p.on) continue;
        if (--p.left <= 0) {
            p.on = false;
            continue;
        }
        if (p.left < kPulseFades) p.opacity = std::max(0.0f, p.opacity - kPulseFade);
        p.gone += moves;
        p.half = kPulseSmall + (kPulseLarge - kPulseSmall) * std::min(1.0f, p.gone / kRange);
        const auto at = static_cast<std::size_t>(p.gone / m_step);
        if (p.gone >= kRange || at >= kRayPoints) {
            p.at = p.at + p.way * moves;
            continue;
        }
        const Vec step = at + 1 == kRayPoints ? m_points[at] - m_points[at - 1] : m_points[at + 1] - m_points[at];
        p.at = m_points[at] + unit(step, barrel) * (p.gone - static_cast<float>(at) * m_step);
        // RAC3 weighs the new way by one over its length.
        p.way = unit(between(p.way, unit(step, barrel) * (1.0f / std::max(length(step), 0.01f)), 0.1f), barrel);
    }
}

}  // namespace rac3::qwack_o_ray
