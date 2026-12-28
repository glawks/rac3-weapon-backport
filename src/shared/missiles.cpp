// SPDX-License-Identifier: GPL-3.0-or-later
#include "shared/missiles.hpp"

#include <cmath>

namespace rac3 {

namespace {
constexpr float kRadians = 3.14159265f / 180.0f;
constexpr float kTurn = 2.0f * 3.14159265f;
// How far above the ground it keeps.
constexpr float kClearance = 0.3f;
// This close to its target it is also pulled straight at it.
constexpr float kPull = 5.0f;
// RAC3 ends a missile that leaves the level's space.
constexpr float kLevelMin = 2.0f, kLevelMax = 1021.0f;

bool in_level(Vec p) {
    const auto in = [](float v) { return v >= kLevelMin && v <= kLevelMax; };
    return in(p.x) && in(p.y) && in(p.z);
}

// Points it along its course, then leans it by `turn` and carries the lean around the course by `spin`.
void point(Missile& m) {
    const Vec side = unit(cross({0.0f, 0.0f, 1.0f}, m.course), {0.0f, 1.0f, 0.0f});
    m.forward = turned(turned(m.course, side, m.turn), m.course, m.spin);
    // It also rolls about its own length by the same angle.
    m.side = turned(turned(side, m.course, m.spin), m.forward, m.spin);
    m.up = cross(m.forward, m.side);
}
}  // namespace

float Missiles::random(float from, float to) {
    m_random ^= m_random << 13;  // xorshift32
    m_random ^= m_random >> 17;
    m_random ^= m_random << 5;
    return from + (to - from) * (static_cast<float>(m_random >> 8) / 16777216.0f);
}

Missile& Missiles::launch(const MissileKind& kind, const Warhead& warhead, Vec from, Vec course, Target target) {
    Missile m;
    m.position = m.before = from;
    m.course = unit(course);
    m.speed = kind.speed;
    m.turn = random(kind.turn_min, kind.turn_max) * kRadians;
    m.spin = random(0.0f, kTurn);
    m.spin_rate = random(kind.spin_min, kind.spin_max) * kRadians;
    if (random(0.0f, 1.0f) < 0.5f) m.spin_rate = -m.spin_rate;
    m.delay = random(0.0f, kind.delay_max);
    m.life = kind.life;
    m.range = kind.range;
    m.target = target;
    m.warhead = warhead;
    point(m);
    m_all.push_back(m);
    return m_all.back();
}

Missiles::End Missiles::step(Missile& m, float seconds, Vec hero, Vec gun, World& world, Contact& contact) {
    if (m.waiting()) {
        m.position = m.before = gun;
        m.delay -= seconds;
        return End::None;
    }
    Vec place, aim;
    if (m.target && !world.find(m.target, place, aim)) m.target = {};
    point(m);
    m.spin = std::remainder(m.spin + m.spin_rate * seconds, kTurn);
    m.before = m.position;
    m.position = m.position + m.forward * (m.speed * seconds);
    if (m.target && length(place - m.position) < kPull) {
        // As fast again as it flies, on top of its flight.
        m.position = m.position + unit(aim - m.position, {}) * (m.speed * seconds);
    } else if (!m.target && m.gathers) {
        m.position = m.position + unit(m.rally - m.position, {}) * (m.speed * seconds);
    }
    if (!in_level(m.position)) {
        m.outside = true;
        return End::Over;
    }
    Vec ground;
    if (world.ground(m.position, m.position - Vec{0.0f, 0.0f, kClearance}, ground)) {
        m.position = ground + Vec{0.0f, 0.0f, kClearance};
    }
    if (world.shot(m.before, m.position, contact)) {
        m.position = contact.point;
        return End::Met;
    }
    m.life -= seconds;
    // Half a tick of slack: added-up ticks are never exactly the whole.
    return m.life > seconds * 0.5f && length(m.position - hero) <= m.range ? End::None : End::Over;
}

}  // namespace rac3
