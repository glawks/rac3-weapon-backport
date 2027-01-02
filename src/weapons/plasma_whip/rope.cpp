// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/plasma_whip/rope.hpp"

#include <algorithm>
#include <cmath>

namespace rac3::plasma_whip {

namespace {
// Lengths along a link of class 6202 and along the last one, of class 6204, at 0.2 of their sizes.
constexpr float kJoint = 0.1943f, kPoint = 0.0785f, kLastJoint = 0.0056f, kLastPoint = 0.1047f;
constexpr float kRestStretch = 0.2f, kLeastTurn = 0.1f, kAboveFloor = 0.15f;

void approach(float& value, float to, float by) { value = value < to ? std::min(value + by, to) : std::max(value - by, to); }

// `part` of the way round from one direction to the other. Unit vectors.
Vec between(Vec from, Vec to, float part) {
    const float angle = std::acos(std::clamp(dot(from, to), -1.0f, 1.0f));
    if (angle < 1e-4f || part >= 1.0f) return to;
    Vec axis = cross(from, to);
    if (length(axis) < 1e-5f) axis = cross(from, std::fabs(from.z) < 0.9f ? Vec{0.0f, 0.0f, 1.0f} : Vec{1.0f, 0.0f, 0.0f});
    return unit(turned(from, unit(axis), angle * part), to);
}
}  // namespace

void Rope::stretch(const Motion& m) {
    // In shares of the way a tick of 60 a second.
    const auto step = [&](float a_tick) { return m_pace.pal ? a_tick * 1.2f : a_tick; };
    switch (m.use) {
    case Use::Swing:
        if (m.timer < m_pace.ticks(7)) {
            m_stretch = 0.25f, m_lag = 0.5f;
        } else {
            approach(m_stretch, m.last_swing ? 0.6f : 0.9f, step(0.2f));
            approach(m_lag, m.last_swing ? 0.8f : 0.9f, step(0.15f));
        }
        return;
    case Use::Slam:
        if (m.timer >= m_pace.ticks(21)) {
            m_stretch = m_lag = 0.8f;
            return;
        }
        if (m.timer >= m_pace.ticks(7)) {
            approach(m_stretch, 0.7f, step(0.1f));
            approach(m_lag, 0.7f, step(0.0333333f));
            return;
        }
        break;
    case Use::Thrown:
        approach(m_lag, 0.9f, step(0.0333333f));
        approach(m_stretch, 0.5f, step(0.0333333f));
        return;
    case Use::Rest:
        break;
    }
    m_stretch = kRestStretch, m_lag = 0.0f;
}

void Rope::place(std::size_t i, Vec at, Vec along) {
    const bool last = i + 1 == kLinks;
    m_links[i] = {at, along, at + along * (last ? kLastJoint : kJoint), at + along * (last ? kLastPoint : kPoint)};
}

void Rope::tick(const Grip& grip, const Motion& motion, const Floor& floor) {
    const Vec before = m_handle, along = unit(grip.x);
    m_handle = grip.at;
    m_start = grip.at + grip.x * kHandleEnd.x + grip.y * kHandleEnd.y + grip.z * kHandleEnd.z;
    m_use = motion.use;
    stretch(motion);
    if (!m_out) {
        // Straight out of the handle, as it is made.
        m_out = true;
        for (std::size_t i = 0; i < kLinks; ++i) place(i, joint_before(i) + along * 0.1f, along), m_wanted[i] = m_links[i].at;
    }

    // Where each one should be, straight on from the one before, but not in the floor.
    for (std::size_t i = 0; i < kLinks; ++i) {
        m_wanted[i] = joint_before(i) + (i == 0 ? along : m_links[i - 1].along) * m_stretch;
        float height = 0.0f;
        if (floor(m_links[i].at + Vec{0.0f, 0.0f, 0.5f}, height)) m_wanted[i].z = std::max(m_wanted[i].z, height + kAboveFloor);
    }
    // How far it has got.
    std::array<Vec, kLinks> ends;
    for (std::size_t i = 0; i < kLinks; ++i) {
        const Vec from = joint_before(i), to = unit(m_wanted[i] - from, along), was = unit(m_links[i].at - from, to);
        ends[i] = from + between(was, to, kLeastTurn + m_lag) * m_stretch;
    }

    const bool swinging = motion.use == Use::Swing;
    const Vec moved = m_handle - before;
    const float heading = length(moved) > 0.0f ? std::atan2(moved.y, moved.x) : 0.0f;
    for (std::size_t i = 0; i < kLinks; ++i) {
        Vec way = ends[i] - joint_before(i);
        if (swinging) {
            // Level, and the first links thrown about by the way his hand moves. The factors are RAC3's.
            constexpr float kThrown[kLinks] = {4.0f, 2.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f};
            const float yaw = std::atan2(way.y, way.x) + heading * kThrown[i];
            way = {std::cos(yaw), std::sin(yaw), 0.0f};
        }
        place(i, ends[i], unit(way, along));
    }
    m_strikes = (motion.use == Use::Swing && motion.timer >= m_pace.ticks(7)) ||
                (motion.use == Use::Slam && motion.timer >= m_pace.ticks(21)) || motion.use == Use::Thrown;
}

}  // namespace rac3::plasma_whip
