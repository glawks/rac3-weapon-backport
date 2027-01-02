// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/agents_of_doom/shots.hpp"

#include <algorithm>
#include <cmath>

namespace rac3::agents_of_doom {

namespace {
constexpr float kPi = 3.1415927f;
constexpr float kBulletSpeed = 25.0f, kBulletRange = 80.0f;  // units a second, and units
constexpr int kBulletLife = 151, kRocketLife = 250, kCometLife = 96;  // ticks
constexpr float kDreadReach = 8.0f;
constexpr std::size_t kDreadLevel = 4;
}  // namespace

void Shots::bullet(Vec from, Vec to, std::size_t level, float damage) {
    const float x = m_random.between(-0.05f, 0.05f), y = m_random.between(-0.05f, 0.05f), z = m_random.between(-0.05f, 0.05f);
    Bullet b;
    b.at = b.before = from;
    b.velocity = unit(to + Vec{x, y, z} - from) * m_pace.a_tick(kBulletSpeed);
    b.level = level, b.damage = damage;
    m_bullets.push_back(b);
}

void Shots::rocket(Vec from, Vec along, Target target, Vec aim, float damage) {
    Rocket r;
    r.id = m_next++;
    r.at = r.before = from, r.way = unit(along);
    r.speed = m_pace.a_tick(m_random.between(1.0f, 3.0f));
    r.most = m_pace.a_tick(m_random.between(12.0f, 17.0f));
    r.gain = m_pace.a_tick(m_random.between(0.5f, 0.9f)) * (m_pace.pal ? 1.2f : 1.0f);
    const float x = m_random.between(-0.75f, 0.75f), y = m_random.between(-0.75f, 0.75f), z = m_random.between(-0.5f, 0.5f);
    r.target = target, r.aim = aim, r.off = {x, y, z};
    r.damage = damage;
    r.trail.fill(from);
    m_rockets.push_back(r);
}

void Shots::comet(Vec from, Vec along, float damage) {
    Comet c;
    c.at = from, c.velocity = along, c.damage = damage;  // a unit a tick, on both kinds of disc
    c.trail.fill(from);
    m_comets.push_back(c);
}

void Shots::dread(Vec at, float damage) {
    m_dreading = true;
    m_dread = {at, damage, 0};
    m_next_events.push_back({ShotEvent::Kind::DreadStarts, at, {0.0f, 0.0f, 1.0f}, kDreadLevel});
}

void Shots::clear() {
    m_bullets.clear(), m_rockets.clear(), m_comets.clear(), m_events.clear(), m_next_events.clear();
    m_dreading = false;
}

void Shots::step(Field& field) {
    m_events = std::move(m_next_events);
    m_next_events.clear();
    const auto all = [&](auto& list) {
        list.erase(std::remove_if(list.begin(), list.end(), [&](auto& one) { return !step(one, field); }), list.end());
    };
    all(m_bullets), all(m_rockets), all(m_comets);
    if (m_dreading) {
        ++m_dread.age;
        const float grown = static_cast<float>(m_dread.age) / static_cast<float>(dread_grows());
        if (grown <= 1.0f) field.blast(m_dread.at, grown * kDreadReach, m_dread.damage);
        if (m_dread.age >= dread_lasts()) m_dreading = false;
    }
}

bool Shots::step(Bullet& b, Field& field) {
    b.before = b.at;
    const Vec to = b.at + b.velocity;
    Contact met;
    if (field.meets(b.at, to, 0.0f, met)) {
        field.hurt(met.point, met.moby >= 0 ? 1.0f : 0.6f, met.moby, b.damage, unit(b.velocity));
        m_events.push_back({ShotEvent::Kind::BulletHit, met.point, unit(met.normal, unit(b.velocity * -1.0f)), b.level});
        return false;
    }
    b.at = to;
    b.gone += length(b.velocity);
    return ++b.age < kBulletLife && b.gone < kBulletRange;
}

// missile_spring_turn towards a place beside its enemy, which comes nearer to it as the rocket does.
bool Shots::step(Rocket& r, Field& field) {
    r.before = r.at;
    Vec aim;
    if (r.target && field.follow(r.target, aim)) {
        r.aim = aim;
    } else {
        r.target = {};
    }
    const Vec left = r.aim - r.at;
    const float away = length(left);
    if (r.target && away > 1e-3f) {
        const Vec to = unit(r.aim + r.off * std::min(1.0f, std::max(away - 1.0f, 0.0f) / 4.0f) - r.at, r.way);
        const float angle = std::acos(std::clamp(dot(to, r.way), -1.0f, 1.0f));
        const bool near = away < 0.25f && angle < kPi * 0.5f;
        r.turning = std::min(r.turning, angle);
        r.turning = std::clamp(r.turning + (near ? 0.5f : 0.03f) * angle - (near ? 1.0f : 0.2f) * r.turning, 0.0f, angle);
        const Vec axis = cross(r.way, to);
        if (length(axis) > 1e-5f) r.way = unit(turned(r.way, unit(axis), r.turning));
    }
    r.speed = std::min(r.speed + r.gain, r.most);
    const Vec to = r.at + r.way * r.speed;
    Contact met;
    const bool hit = field.meets(r.at, to, 0.25f, met);
    if (hit || ++r.age >= kRocketLife) {
        const Vec at = hit ? met.point : to;
        field.hurt(at, 1.0f, hit ? met.moby : -1, r.damage, r.way);
        m_events.push_back({ShotEvent::Kind::RocketHit, at, hit ? unit(met.normal, r.way * -1.0f) : r.way * -1.0f, kDreadLevel});
        return false;
    }
    r.at = to;
    for (std::size_t i = r.trail.size() - 1; i > 0; --i) r.trail[i] = r.trail[i - 1];
    r.trail[0] = r.at;
    return true;
}

// As the Suck Cannon's V5 shoots, without a target of its own.
bool Shots::step(Comet& c, Field& field) {
    const Vec from = c.at;
    c.at = c.at + c.velocity;
    c.velocity.z -= 0.5f * (m_pace.pal ? 0.0004f : 0.000277777785f);
    for (std::size_t i = 2; i > 0; --i) c.trail[i] = c.trail[i] + (c.trail[i - 1] - c.trail[i]) * 0.2f;
    c.trail[0] = c.at;
    Contact met;
    if (!field.meets(from, c.at, 0.05f, met)) return ++c.age < kCometLife;
    field.hurt(met.point, 2.0f, met.moby, c.damage, unit(c.velocity));
    field.noise(Noise::Burst, met.point);
    m_events.push_back({ShotEvent::Kind::CometHit, met.point, unit(met.normal, unit(c.velocity * -1.0f)), 1});
    return false;
}

}  // namespace rac3::agents_of_doom
