// SPDX-License-Identifier: GPL-3.0-or-later
#include "shared/missiles.hpp"

#include <cmath>

namespace rac3 {

namespace {
constexpr float kRadians = 3.14159265f / 180.0f;
constexpr float kTurn = 2.0f * 3.14159265f;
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

void Missiles::launch(const MissileKind& kind, Vec from, Vec course) {
    Missile m;
    m.position = from;
    m.course = unit(course);
    m.speed = kind.speed;
    m.turn = random(kind.turn_min, kind.turn_max) * kRadians;
    m.spin = random(0.0f, kTurn);
    m.spin_rate = random(kind.spin_min, kind.spin_max) * kRadians;
    if (random(0.0f, 1.0f) < 0.5f) m.spin_rate = -m.spin_rate;
    m.delay = random(0.0f, kind.delay_max);
    m.life = kind.life;
    m.range = kind.range;
    point(m);
    m_all.push_back(m);
}

bool Missiles::step(Missile& m, float seconds, Vec hero, Vec gun) {
    if (m.waiting()) {
        m.position = gun;
        m.delay -= seconds;
        return true;
    }
    point(m);
    m.spin = std::remainder(m.spin + m.spin_rate * seconds, kTurn);
    m.position = m.position + m.forward * (m.speed * seconds);
    m.life -= seconds;
    // Half a tick of slack: added-up ticks are never exactly the whole.
    return m.life > seconds * 0.5f && in_level(m.position) && length(m.position - hero) <= m.range;
}

}  // namespace rac3
