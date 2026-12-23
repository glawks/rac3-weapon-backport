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
constexpr float kLeaveBehind = 30.0f;  // units from the hero
// The rings' radius (func_L01_003753F8 and func_L01_00375C70): three times the hole's size, 0.5.
constexpr float kFullRadius = 1.5f, kGrow = 0.03f, kShrink = 0.125f;  // the last two a tick, on every disc

// vec_set_length: a negative length turns it round, and nothing stays nothing.
Vec set_length(Vec v, float to) { return unit(v, {}) * to; }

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
bool Rifts::step(Rift& r, Vec hero, World& world) {
    switch (r.state) {
    case Rift::State::Flying:
        return fly(r, world);
    case Rift::State::Opening:
        open(r);
        return true;
    case Rift::State::Open:
        ++r.timer;
        r.radius = std::min(r.radius + kGrow, kFullRadius);
        if (r.timer >= m_pace.open || length(r.position - hero) > kLeaveBehind) {
            r.timer = 0;
            r.state = Rift::State::Closing;
        }
        return true;
    case Rift::State::Closing:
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
