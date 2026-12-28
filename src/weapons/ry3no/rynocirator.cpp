// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/ry3no/rynocirator.hpp"

namespace rac3::ry3no {

namespace {
constexpr int kRays = 24;
constexpr float kRayTurn = 0.034906585f;                     // radians a tick
constexpr float kRayLength = 4.0f, kRayGrowth = 0.06f;       // units, units a tick
}  // namespace

float Strikes::random() {
    m_random ^= m_random << 13;  // xorshift32
    m_random ^= m_random >> 17;
    m_random ^= m_random << 5;
    return static_cast<float>(m_random >> 8) / 8388608.0f - 1.0f;
}

void Strikes::clear() {
    m_all.clear();
    m_rays.clear();
    m_shown = false;
    m_flash = 0.0f;
}

// Each points at a right angle to the way it is seen from.
bool Strikes::make_rays(Vec from, Vec eye) {
    if (!m_rays.empty()) return false;
    m_rays_from = from;
    m_length = kRayLength;
    const Vec view = unit(eye - from);
    for (int i = 0; i < kRays; ++i) {
        const Vec axis = unit({random(), random(), random()});
        m_rays.push_back({axis, unit(cross(axis, view), {0.0f, 0.0f, 1.0f})});
    }
    return true;
}

void Strikes::tick(float seconds, Vec eye, const std::function<void(const Strike&)>& due) {
    // Half a tick of slack: added-up ticks are never exactly the whole.
    const float over = seconds * 0.5f;
    std::size_t kept = 0;
    m_shown = false;
    m_flash = 0.0f;
    for (Strike& s : m_all) {
        bool strikes = false;
        if (s.delay > 0.0f) {
            s.delay -= seconds;
        } else if (!s.there) {
            s.there = true;
            s.rays = make_rays(s.place, eye);
        } else if (s.unseen > over) {
            s.unseen -= seconds;
        } else if (s.build > over) {
            s.build -= seconds;
            m_shown = m_shown || (s.rays && !m_rays.empty());
            // Four times over the picture, a grey of `level` as strong as itself: its colour is of 255,
            // its opacity of 128.
            const float level = 128.0f - 2.0f * s.build / seconds;
            m_flash += 4.0f * level * level / (255.0f * 128.0f);
        } else {
            strikes = true;
        }
        if (strikes) {
            due(s);
            m_rays.clear();
            m_shown = false;
        } else {
            m_all[kept++] = s;
        }
    }
    m_all.resize(kept);
    if (m_flash > 1.0f) m_flash = 1.0f;
    if (!m_shown) return;
    m_length += kRayGrowth;
    for (Ray& r : m_rays) r.along = turned(r.along, r.axis, kRayTurn);
}

}  // namespace rac3::ry3no
