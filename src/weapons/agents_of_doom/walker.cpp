// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/agents_of_doom/walker.hpp"

#include <algorithm>
#include <cmath>

namespace rac3::agents_of_doom {

namespace {
constexpr float kPi = 3.1415927f, kDegree = 0.017453292f;
// agent_spawn's settings: its size, how high a step it takes and how deep a drop, and its gravity.
constexpr float kRadius = 0.45f, kStepUp = 0.75f, kStepDown = 1.0f, kGravity = 0.00272222236f;
constexpr float kOffGround = 0.25f;
constexpr float kSteep = 0.35f;     // a surface whose normal points up less than this is a wall
constexpr float kLeap = 9.0f;
constexpr float kLeastWay = 12.0f;  // how far it looks for a way around
constexpr Vec kUp = {0.0f, 0.0f, 1.0f};

void approach(float& value, float goal, float by) {
    value = value < goal ? std::min(value + by, goal) : std::max(value - by, goal);
}

// The common part of both: the speed for what is left to go. True when it gets there in this tick.
bool eased_speed(float& speed, float left, float gain, float brake, float most) {
    if (speed * left < 0.0f) {
        speed += speed < 0.0f ? brake : -brake;
        return false;
    }
    const float stop = speed * speed / brake * 0.5f, away = std::fabs(left);
    if (away < stop) {
        approach(speed, 0.0f, stop < away + std::fabs(speed) ? brake : brake * 1.1f);
    } else {
        const float fast = std::min(most, std::sqrt(2.0f * brake * away));
        approach(speed, left < 0.0f ? -fast : fast, gain);
    }
    return std::fabs(speed) >= away;
}
}  // namespace

void ease(float& value, float& speed, float goal, float gain, float brake, float most) {
    const float left = goal - value;
    if (speed == 0.0f && left == 0.0f) return;
    if (eased_speed(speed, left, gain, brake, most)) {
        value = goal;
    } else {
        value += speed;
    }
}

void turn_to(float& angle, float& speed, float goal, float gain, float brake, float most) {
    const float left = std::remainder(goal - angle, 2.0f * kPi);
    if (speed == 0.0f && left == 0.0f) return;
    angle = eased_speed(speed, left, gain, brake, most) ? goal : angle + speed;
    angle = std::remainder(angle, 2.0f * kPi);
}

void Walker::place(Vec place, float way) {
    at = place, heading = way;
    speed = m_turning = m_fall = 0.0f;
}

void Walker::step(Vec goal, const Gait& gait, float short_of, Field& field) {
    const Vec left = {goal.x - at.x, goal.y - at.y, 0.0f};
    const float away = length(left);
    const float wanted = std::min(gait.most, std::sqrt(2.0f * gait.gain * std::max(away - short_of, 0.0f)));
    approach(speed, wanted, gait.gain);
    if (away > 1e-3f) move(unit(left) * std::min(speed, away), field);
    settle(field);
}

// RAC3 pushes its sphere out of what it touches. Here two looks ahead do that, a knee and a body high.
void Walker::move(Vec by, Field& field) {
    Vec left = by;
    for (int turn = 0; turn < 2; ++turn) {
        const float far = std::hypot(left.x, left.y);
        if (far < 1e-5f) break;
        const Vec ahead = Vec{left.x, left.y, 0.0f} * (1.0f / far);
        bool met = false;
        for (const float high : {kStepUp + 0.05f, 1.2f}) {
            const Vec from = at + kUp * high;
            Contact contact;
            if (!field.wall(from, from + ahead * (far + kRadius), contact)) continue;
            const Vec normal = unit(contact.normal, ahead * -1.0f);
            if (normal.z > kSteep) continue;
            const Vec out = unit({normal.x, normal.y, 0.0f}, ahead * -1.0f);
            const float room = flat_distance(contact.point, from) - kRadius;
            // Up to the wall, and what is left of the step along it.
            const Vec along = {left.x, left.y, 0.0f}, kept = along - out * std::min(dot(along, out), 0.0f);
            left = Vec{kept.x, kept.y, left.z} + out * std::max(0.0f, std::min(-room, 0.05f));
            met = true;
            break;
        }
        if (!met) {
            at = at + left;
            return;
        }
        if (turn == 1) break;
    }
    at.z += by.z;
}

// Onto the ground under it when there is some within a step, and down through the air when there is none.
void Walker::settle(Field& field) {
    Contact ground;
    const float reach = kStepDown + m_fall;
    if (field.wall(at + kUp * (kStepUp + 0.1f), at - kUp * (m_fall > 0.0f ? m_fall + 0.1f : reach), ground) && ground.normal.z >= 0.0f) {
        at.z = ground.point.z;
        m_fall = 0.0f;
        return;
    }
    m_fall = std::min(m_fall + m_pace.gravity(kGravity), m_pace.a_tick(30.0f));
    at.z -= m_fall;
}

void Walker::stand(Field& field) {
    speed = 0.0f;
    settle(field);
}

void Walker::face(Vec goal) {
    turn_to(heading, m_turning, std::atan2(goal.y - at.y, goal.x - at.x), m_pace.gravity(0.5f * kDegree), m_pace.gravity(0.5f * kDegree),
            m_pace.a_tick(1800.0f * kDegree));
}

void Walker::face_slowly(Vec goal) {
    const float gain = m_pace.a_tick(m_pace.a_tick(260.0f * kDegree));
    turn_to(heading, m_turning, std::atan2(goal.y - at.y, goal.x - at.x), gain, gain, m_pace.a_tick(60.0f * kDegree));
}

void Walker::face_as_hero(Vec goal) {
    const float gain = m_pace.a_tick(m_pace.a_tick(800.0f * kDegree));
    turn_to(heading, m_turning, std::atan2(goal.y - at.y, goal.x - at.x), gain, gain, m_pace.a_tick(800.0f * kDegree));
}

bool Walker::straight(Vec goal, Field& field) const {
    Contact contact;
    return !field.wall(at + kUp * 0.5f, goal + kUp * 0.5f, contact);
}

Vec Walker::way(Vec goal, float aim_height, Field& field) const {
    const Vec from = at + kUp * 0.5f, to = goal + kUp * std::max(aim_height, 0.5f);
    Contact contact;
    if (length(to - from) >= 60.0f || !field.wall(from, to, contact)) return goal;
    const float towards = std::atan2(to.y - from.y, to.x - from.x), far = std::max(flat_distance(from, to), kLeastWay);
    Vec best = goal;
    float best_way = 0.0f, best_left = 1e9f;
    for (float spread = 10.0f; spread <= 160.0f; spread += 10.0f) {
        for (const float side : {1.0f, -1.0f}) {
            const float angle = towards + side * spread * kDegree;
            const Vec beside = from + Vec{std::cos(angle), std::sin(angle), 0.0f} * far;
            if (!field.wall(from, beside, contact)) return beside - kUp * 0.5f;
            const float gone = flat_distance(contact.point, at), left = flat_distance(contact.point, goal);
            if (spread < 60.0f && gone > best_way && left < best_left) best = contact.point, best_way = gone, best_left = left;
        }
    }
    return best;
}

Walker::Edge Walker::edge(Vec goal, Field& field, Vec& landing) const {
    const Vec ahead = unit({goal.x - at.x, goal.y - at.y, 0.0f}, {std::cos(heading), std::sin(heading), 0.0f});
    Contact ground;
    // At a wall there is nothing to fall off.
    const Vec high = kUp * (kStepUp + kOffGround);
    if (m_fall > 0.0f || field.wall(at + high, at + ahead + high, ground)) return Edge::None;
    if (field.wall(at + ahead + high, at + ahead - kUp * kStepDown, ground)) return Edge::None;
    const Vec over = at + ahead * kLeap;
    if (!field.wall(over + kUp * 6.0f, over - kUp * 2.0f, ground)) return Edge::Nowhere;
    const Vec normal = unit(ground.normal, kUp);
    if (std::atan2(std::hypot(normal.x, normal.y), normal.z) >= 10.0f * kDegree) return Edge::Nowhere;
    // Half a unit past where that ground begins.
    landing = ground.point;
    for (float far = 2.0f; far < kLeap; far += 1.0f) {
        const Vec beside = at + ahead * far;
        Contact nearer;
        const float z = landing.z;
        if (!field.wall({beside.x, beside.y, z + 0.5f}, {beside.x, beside.y, z - 0.5f}, nearer)) continue;
        landing = nearer.point + ahead * 0.5f;
        break;
    }
    return Edge::Jump;
}

void Walker::push(Vec by, Field& field) {
    const Vec to = at + Vec{by.x, by.y, 0.0f} + unit({by.x, by.y, 0.0f}, {}) * 0.2f;
    Contact ground;
    if (field.wall(to + kUp * kStepUp, to - kUp * kStepUp, ground)) move({by.x, by.y, 0.0f}, field);
}

}  // namespace rac3::agents_of_doom
