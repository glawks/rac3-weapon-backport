// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/rift_inducer/rifts.hpp"

#include <algorithm>
#include <cmath>

namespace rac3::rift_inducer {

namespace {
constexpr float kPi = 3.1415927f;
constexpr float kFirstSway = 0.1f, kSway = 0.05f;  // units a tick
constexpr float kOffWall = 0.5f;
constexpr float kLevelStart = 2.0f, kLevelEnd = 1021.0f;
constexpr float kLeaveBehind = 30.0f;        // units from the hero
constexpr float kLeaveWithVictim = 50.0f;    // from its victim to the hero, or to the hole
constexpr float kSize = 0.5f;                // of every hole
constexpr float kReach = 9.0f + kSize;
constexpr float kMinPull = 7.0f, kMaxPull = 23.0f;
constexpr float kSwallowed = 0.1f;           // units from the middle
constexpr Vec kSpin = {0.1f, -0.2f, 0.3f};   // radians a tick, on every disc
constexpr float kLeft = 0.99f;               // of its scale after a tick
constexpr int kShrinkTicks = 30;
// The rings' radius (func_L01_003753F8 and func_L01_00375C70): three times the hole's size, 0.5.
constexpr float kFullRadius = 1.5f, kGrow = 0.03f, kShrink = 0.125f;  // the last two a tick, on every disc

// vec_set_length: a negative length turns it round, and nothing stays nothing.
Vec set_length(Vec v, float to) { return unit(v, {}) * to; }

float wrapped(float angle) { return std::remainder(angle, 2.0f * kPi); }

// vec_spring (func_L01_00448340, and func_L01_00448148 for its speed): `at` goes towards `to`, faster
// and faster up to `most`.
void spring(Vec& at, Vec to, float& speed, float gain, float damping, float most) {
    const Vec way = to - at;
    const float distance = length(way);
    speed = std::clamp(speed, -distance, distance);
    speed += gain * distance - damping * speed;
    speed = std::clamp(speed, -most, most);
    speed = std::clamp(speed, -distance, distance);
    at = at + set_length(way, speed);
    if (std::fabs(distance - speed) < most * 0.01f) {
        at = to;
        speed = 0.0f;
    }
}

bool outside(Vec p) {
    const auto off = [](float x) { return x < kLevelStart || x > kLevelEnd; };
    return off(p.x) || off(p.y) || off(p.z);
}
}  // namespace

void Rifts::launch(Vec from, Vec along, Vec up, Vec side) {
    Rift r;
    r.position = from;
    r.velocity = set_length(along, m_random.between(kMinSpeed, kMaxSpeed) / m_pace.rate);
    r.sway_up = set_length(up, kFirstSway);
    r.sway_side = side;
    r.rotation = m_random.between(-kPi, kPi);
    r.pull = m_random.between(kMinPull, kMaxPull);
    r.id = ++m_last_id;
    m_all.push_back(r);
    m_over.push_back(false);
}

void Rifts::clear() {
    m_all.clear();
    m_over.clear();
    m_open.fill(0);
}

// False once it is over.
bool Rifts::step(Rift& r, Vec hero, World& world, float damage, Victims& victims) {
    switch (r.state) {
    case Rift::State::Flying:
        return fly(r, world);
    case Rift::State::Opening:
        open(r);
        return true;
    case Rift::State::Open:
        ++r.timer;
        r.radius = std::min(r.radius + kGrow, kFullRadius);
        if (r.victim.target ? length(r.parts[0].place - r.position) > kLeaveWithVictim ||
                                  length(r.parts[0].place - hero) > kLeaveWithVictim
                            : r.timer >= m_pace.open || length(r.position - hero) > kLeaveBehind) {
            r.timer = 0;
            r.state = Rift::State::Closing;
        }
        if (r.victim.target) {
            draw_in(r, victims);
        } else {
            catch_one(r, damage, victims);
        }
        return true;
    case Rift::State::Closing:
        if (r.victim.target) {
            // It opens again for what it has. RAC3 counts one that is too far off as swallowed.
            if (length(r.parts[0].place - r.position) > kLeaveWithVictim) {
                victims.swallow(r.victim);
                r.victim = {};
            } else {
                r.state = Rift::State::Open;
                r.timer = 0;
            }
        }
        r.radius = std::max(r.radius - kShrink, 0.0f);
        if (++r.timer < m_pace.closing) return true;
        leave_place(r);
        return false;
    }
    return false;
}

bool Rifts::fly(Rift& r, World& world) {
    const Vec before = r.position;
    const float speed = length(r.velocity);
    r.position = r.position + r.velocity;
    r.rotation = std::remainder(r.rotation + m_pace.turn, 2.0f * kPi);
    // While the cosine is below 0 both turn round every tick, as RAC3's do.
    r.sway_up = set_length(r.sway_up, std::cos(r.rotation) * kSway);
    r.sway_side = set_length(r.sway_side, std::cos(r.rotation) * kSway);
    r.velocity = set_length(r.velocity + r.sway_up + r.sway_side, speed * m_pace.drag);
    if (outside(r.position)) return false;
    ++r.timer;
    Contact contact;
    const bool met = world.shot(before, r.position, contact);
    if (met) r.position = contact.point + set_length(contact.normal, kOffWall);
    if (met || r.timer >= m_pace.flight) {
        r.timer = 0;
        r.state = Rift::State::Opening;
    }
    return true;
}

// What it takes is drawn in from the next tick on.
void Rifts::catch_one(Rift& r, float damage, Victims& victims) {
    for (const Victim& v : victims.near(r.position, kReach, damage)) {
        r.parts.clear();
        if (!victims.take(v, damage, r.parts) || r.parts.empty()) continue;
        r.victim = v;
        return;
    }
}

void Rifts::draw_in(Rift& r, Victims& victims) const {
    const float strength = r.pull * kSize * 1.5f;
    const float gain = strength * m_pace.gain, most = strength / m_pace.rate;
    for (std::size_t i = 0; i < r.parts.size(); ++i) {
        Pose& p = r.parts[i];
        spring(p.place, r.position, i == 0 ? r.speed : r.part_speed, gain, gain, most);
        p.angles = {wrapped(p.angles.x + kSpin.x), wrapped(p.angles.y + kSpin.y), wrapped(p.angles.z + kSpin.z)};
        if (i > 0) {
            p.scale *= m_pace.part_left;
        } else if (r.shrunk < kShrinkTicks) {
            p.scale *= kLeft;
        }
    }
    ++r.shrunk;
    // A crate that broke when it was taken is drawn in unseen, and keeps the hole busy as in RAC3.
    if (!victims.put(r.victim, r.parts) && !r.victim.crate) {
        r.victim = {};
        return;
    }
    if (length(r.parts[0].place - r.position) >= kSwallowed) return;
    victims.swallow(r.victim);
    r.victim = {};
}

void Rifts::open(Rift& r) {
    if (std::find(m_open.begin(), m_open.end(), 0u) == m_open.end()) make_room();
    *std::find(m_open.begin(), m_open.end(), 0u) = r.id;
    r.state = Rift::State::Open;
}

// All six are open: one of the first four closes. It keeps its count of ticks, as RAC3's does, so one
// that has been open for longer than closing takes is gone at once.
void Rifts::make_room() {
    std::uint32_t& place = m_open[static_cast<std::size_t>(m_random.whole(0, 3))];
    for (Rift& r : m_all) {
        if (r.id == place) r.state = Rift::State::Closing;
    }
    place = 0;
}

void Rifts::leave_place(const Rift& r) { std::replace(m_open.begin(), m_open.end(), r.id, 0u); }

}  // namespace rac3::rift_inducer
