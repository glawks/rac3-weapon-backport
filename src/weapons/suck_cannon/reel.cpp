// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/suck_cannon/reel.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace rac3::suck_cannon {

namespace {
// The rings its balls are at and their sizes, the near end first.
struct Ball {
    std::size_t ring;
    float radius;
};
constexpr std::array<Ball, 4> kBalls = {{{2, 1.2f}, {4, 1.4f}, {6, 1.7f}, {8, 1.9f}}};
// RAC3 asks for the collision mesh itself. A bounding sphere reaches further than that.
constexpr float kOfItsSphere = 0.6f;
constexpr float kIn = 0.1f;  // units from the muzzle
}  // namespace

void Reel::grab(const Vortex& vortex, std::size_t capacity, Catcher& catcher) {
    if (m_held.size() + m_coming.size() >= capacity) return;
    const std::vector<Prey> all = catcher.prey();
    for (const Ball& ball : kBalls) {
        const Vec at = vortex.centres()[ball.ring];
        const Prey* best = nullptr;
        float nearest = 0.0f;
        for (const Prey& p : all) {
            const float away = length(p.centre - at) - p.radius * kOfItsSphere;
            if (away > ball.radius || (best != nullptr && away >= nearest)) continue;
            best = &p, nearest = away;
        }
        if (best == nullptr) continue;
        Coming c;
        c.prey = *best;
        if (catcher.take(c.prey, c.parts) && !c.parts.empty()) m_coming.push_back(std::move(c));
        return;
    }
}

void Reel::tick(Vec muzzle, Catcher& catcher) {
    // vec_spring with the numbers of each kind of disc: faster the further off it is, up to a limit.
    const float gain = m_pace.pal ? 0.014f : 0.00972222257f, damping = m_pace.pal ? 0.024f : 0.0166666675f;
    const float fastest = m_pace.pal ? 0.8f : 0.666666687f, parts_shrink = m_pace.pal ? 0.952f : 0.96f;
    const auto angle = [](float a, float by) { return std::remainder(a + by, 6.2831853f); };
    std::vector<Coming> left;
    for (Coming& c : m_coming) {
        for (std::size_t i = 0; i < c.parts.size(); ++i) {
            Pose& p = c.parts[i];
            const Vec off = muzzle - p.place;
            const float distance = length(off);
            c.speed = std::min(c.speed, distance);
            c.speed = std::clamp(c.speed + gain * distance - damping * c.speed, 0.0f, std::min(fastest, distance));
            p.place = distance - c.speed < fastest * 0.01f ? muzzle : p.place + unit(off) * c.speed;
            p.scale *= i == 0 ? 0.97f : parts_shrink;
            p.angles = {angle(p.angles.x, 0.1f), angle(p.angles.y, -0.2f), angle(p.angles.z, 0.3f)};
        }
        if (!catcher.put(c.prey, c.parts)) continue;
        if (length(c.parts.front().place - muzzle) >= kIn) {
            left.push_back(std::move(c));
            continue;
        }
        m_held.push_back(c.prey.thing);
        catcher.swallow(c.prey);
    }
    m_coming = std::move(left);
}

bool Reel::take_out(int& thing) {
    if (m_held.empty()) return false;
    thing = m_held.front();
    m_held.erase(m_held.begin());
    return true;
}

}  // namespace rac3::suck_cannon
