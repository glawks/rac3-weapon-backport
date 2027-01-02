// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/infector/blobs.hpp"

#include <algorithm>
#include <cmath>

namespace rac3::infector {

namespace {
constexpr float kPi = 3.1415927f;
constexpr float kSmallest = 2.0f, kLargest = 1021.0f;  // places in a level

// V1 to V4's.
constexpr float kBallGravity = 0.004055556f, kBallDrag = 0.995f;
constexpr float kBallRadius = 0.075f, kBallKeep = 0.89f;
constexpr float kSeeks = 5.0f, kTouches = 1.0f, kSmashes = 1.5f;
constexpr float kBallScale = 0.058791641f;  // its class's own
// V5's.
constexpr float kBombRadius = 0.25f, kBombKeep = 0.25f;
constexpr float kLands = 0.5f;              // on ground this level or more: it bounces off anything steeper
constexpr float kBombScale = 0.0165f, kSmallScale = 0.0125f;
constexpr float kBombReach = 5.0f, kBombSmashes = 2.5f;

bool outside(Vec v) {
    const auto out = [](float x) { return !(x >= kSmallest && x <= kLargest); };
    return out(v.x) || out(v.y) || out(v.z);
}
}  // namespace

int infection_ticks(float power, float health) {
    return health > 0.0f ? static_cast<int>(std::min(power / health * 600.0f, 36000.0f)) : 0;
}

Blob Blobs::made(Blob::Kind kind, Vec at, Vec velocity) {
    Blob b;
    b.id = m_next_id++, b.kind = kind, b.at = at, b.velocity = velocity;
    const float turn = m_random.between(-kPi, kPi), tip = m_random.between(-kPi, kPi), roll = m_random.between(-kPi, kPi);
    b.x = {std::cos(turn) * std::cos(tip), std::sin(turn) * std::cos(tip), std::sin(tip)};
    b.y = turned(unit(cross(std::fabs(b.x.z) < 0.9f ? Vec{0.0f, 0.0f, 1.0f} : Vec{1.0f, 0.0f, 0.0f}, b.x)), b.x, roll);
    b.z = cross(b.x, b.y);
    b.spin_axis = b.y;
    if (kind == Blob::Kind::Ball) {
        b.left = m_pace.ticks(m_random.whole(300, 500));
        b.spin = m_random.between(0.05235988f, 0.10471976f);
        b.size = kBallScale * m_random.between(0.25f, 0.3f);
    } else {
        b.spin = m_pace.a_tick(m_random.between(kPi, 2.0f * kPi));
        b.size = kind == Blob::Kind::Bomb ? kBombScale : kSmallScale;
    }
    return b;
}

void Blobs::shoot(Vec from, Vec direction) { m_blobs.push_back(made(Blob::Kind::Ball, from, direction * kBallSpeed)); }
void Blobs::throw_bomb(Vec from, Vec velocity) { m_blobs.push_back(made(Blob::Kind::Bomb, from, velocity)); }

void Blobs::clear() {
    m_blobs.clear();
    m_bursts.clear();
    m_ends.clear();
}

void Blobs::turn(Blob& b) const {
    b.x = unit(turned(b.x, b.spin_axis, b.spin));
    b.y = unit(cross(cross(b.x, turned(b.y, b.spin_axis, b.spin)), b.x), b.y);
    b.z = cross(b.x, b.y);
}

void Blobs::step(std::size_t level, const Balance& balance, Vec eye, Field& field) {
    m_ends.clear();
    for (Burst& b : m_bursts) --b.left, b.fresh = false;
    m_bursts.erase(std::remove_if(m_bursts.begin(), m_bursts.end(), [](const Burst& b) { return b.left <= 0; }), m_bursts.end());

    const float power = balance.power[std::min(level, kLevels - 1)];
    std::vector<Blob> left;
    for (Blob b : m_blobs) {
        const bool over = b.kind == Blob::Kind::Ball ? roll(b, power, balance, field) : fall(b, field);
        if (!over) {
            turn(b);
            left.push_back(b);
            continue;
        }
        if (outside(b.at) || !std::isfinite(length(b.velocity))) continue;
        m_ends.push_back({b.kind, b.at});
        switch (b.kind) {
        case Blob::Kind::Ball:
            field.noise(Noise::Burst, b.at);
            for (const Near& n : field.near(b.at, kTouches)) {
                if (!n.breakable && !n.immune && !n.infected) field.infect(n, infection_ticks(power, n.health));
            }
            field.smash(b.at, kSmashes);
            break;
        case Blob::Kind::Bomb:
            field.noise(Noise::BombBurst, b.at);
            burst(b.at, power, eye, field);
            break;
        case Blob::Kind::Small:
            // RAC3 marks the enemies within 3 as infected here but sets no time for it, so it is over at once.
            field.noise(Noise::SmallBurst, b.at);
            field.smash(b.at, kSmashes);
            break;
        }
    }
    m_blobs = std::move(left);
    m_blobs.insert(m_blobs.end(), m_new.begin(), m_new.end());
    m_new.clear();
}

bool Blobs::roll(Blob& b, float power, const Balance& balance, Field& field) {
    if (b.quiet > 0) --b.quiet;
    Sweep s;
    s.from = b.at, s.to = b.at + b.velocity;
    s.velocity = b.velocity * kBallDrag;
    s.velocity.z -= m_pace.gravity(kBallGravity);
    s.radius = kBallRadius;
    s.keep = m_pace.pal ? (kBallKeep - 1.0f) * 1.2f + 1.0f : kBallKeep;
    const Swept met = field.sweep(s);
    b.at = met.hit ? met.at : s.to, b.velocity = met.hit ? met.velocity : s.velocity;
    if (outside(b.at)) return true;

    if (met.hit) {
        // Off the ground towards the nearest enemy that can be infected, as fast sideways as it was.
        const std::vector<Near> around = field.near(b.at, kSeeks);
        const Near* best = nullptr;
        for (const Near& n : around) {
            if (n.breakable || n.immune || n.infected || !n.seen) continue;
            if (best == nullptr || length(n.place - b.at) < length(best->place - b.at)) best = &n;
        }
        const float flat = std::hypot(b.velocity.x, b.velocity.y);
        if (best != nullptr && flat > 0.0f) {
            const Vec way = best->aim - b.at;
            const Vec turned_to = unit({way.x, way.y, 0.0f}, unit({b.velocity.x, b.velocity.y, 0.0f})) * std::max(flat, m_pace.a_tick(4.0f));
            b.velocity = {turned_to.x, turned_to.y, b.velocity.z};
        }
        // It rolls the way it goes, slower towards its end.
        const Vec side = {-b.velocity.y, b.velocity.x, 0.0f};
        b.spin_axis = unit(side, b.spin_axis);
        b.spin = m_pace.a_tick(static_cast<float>(b.left + 1) * 0.017453292f);
        if (b.quiet <= 0) {
            field.noise(Noise::Bounce, b.at);
            b.quiet = m_pace.ticks(7);
        }
        if (length(b.velocity) <= m_pace.a_tick(0.5f)) b.left = 0;
    }

    bool over = false;
    const std::vector<Near> touched = field.near(b.at, kTouches);
    if (!touched.empty()) {
        const Near& first = touched.front();
        if (!first.breakable && !first.immune && !first.infected && first.health <= balance.weak) {
            field.infect(first, infection_ticks(power, first.health));
        } else {
            over = true;
        }
    }
    return --b.left <= 0 || (met.hit && material_class(met.surface) != 0) || over;
}

bool Blobs::fall(Blob& b, Field& field) {
    Sweep s;
    s.from = b.at, s.to = b.at + b.velocity;
    s.velocity = b.velocity;
    s.velocity.z -= m_pace.gravity(kBombGravity);
    s.radius = kBombRadius, s.keep = kBombKeep;
    const Swept met = field.sweep(s);
    b.at = met.hit ? met.at : s.to, b.velocity = met.hit ? met.velocity : s.velocity;
    return outside(b.at) || (met.hit && (met.moby >= 0 || met.normal.z >= kLands));
}

// infecto_burst_start_fx and the first tick of infecto_burst_update.
void Blobs::burst(Vec at, float power, Vec eye, Field& field) {
    for (const Near& n : field.near(at, kBombReach)) {
        if (!n.breakable && !n.immune) field.infect(n, infection_ticks(power, n.health));
    }
    field.smash(at, kBombSmashes);
    m_bursts.push_back({at, m_pace.ticks(kBurstTicks), true});

    const Vec from = at + Vec{0.0f, 0.0f, 0.5f};
    const auto any = [&] { return m_random.between(-1.0f, 1.0f); };
    for (int i = 0; i < 5; ++i) {
        const float x = any(), y = any(), up = m_random.between(1.0f, 2.0f);
        const Vec velocity = unit({x, y, up}) * m_pace.a_tick(2.0f * m_random.between(3.5f, 5.0f));
        m_new.push_back(made(Blob::Kind::Ball, from, velocity));
    }
    Vec way = eye - at;
    const float away = length(way);
    way.z += away * 0.5f;
    const float x = any(), y = any(), z = any();
    Vec velocity = unit({x, y, z}) * m_pace.a_tick(away / 5.0f) + unit(way) * m_pace.a_tick(away * 2.0f);
    const float fastest = m_pace.a_tick(10.0f);
    if (length(velocity) > fastest) velocity = unit(velocity) * fastest;
    m_new.push_back(made(Blob::Kind::Small, from, velocity));
}

}  // namespace rac3::infector
