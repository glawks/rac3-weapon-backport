// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/annihilator/shots.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

#include "shared/damage.hpp"

namespace rac3::annihilator {

namespace {
constexpr float kPi = 3.1415927f, kSecond = 60.0f;  // ticks
constexpr float kEightyDegrees = 1.3962634f;
constexpr Vec kUp = {0.0f, 0.0f, 1.0f};

// The rocket
constexpr float kRange = 75.0f;        // units flown, and from the hero
constexpr float kClearance = 0.25f;    // above the ground
constexpr float kBlastReach = 0.75f;   // annihilator_missile_blast

// The mine: its own numbers are at D_L01_001DC8E0
constexpr float kMineKeep = 0.95f;          // the part of its speed into a surface that it leaves with
constexpr float kMineLifeMin = 240.0f, kMineLifeMax = 360.0f, kMineArm = 70.0f;  // ticks
constexpr float kMineSize = 0.125f, kHeavySize = 0.25f;  // units
constexpr float kGravity = 0.00405555591f;  // units a tick a tick
constexpr float kNotices = 7.0f;            // units: an enemy it bounces to
constexpr float kSlowest = 0.0666666701f;   // units a tick, when it does
constexpr float kSetOff = 2.0f, kHeavySetOff = 7.0f;  // units: what sets it off
constexpr float kQuiet = 10.0f;             // ticks

// The small rocket
constexpr float kSeekerLife = 300.0f, kSeekerBlind = 16.0f, kSeekerSize = 0.25f, kSeekerReach = 1.0f;
constexpr float kLooks = 15.0f, kLooksOn = 30.0f, kLooksOnFrom = 61.0f;
constexpr float kLooksEvery = 6.0f;         // ticks, while it has none

bool in_level(Vec p) {
    const auto in = [](float v) { return v >= 2.0f && v <= 1021.0f; };
    return in(p.x) && in(p.y) && in(p.z);
}

Vec from_angles(float speed, float around, float rise) {
    return Vec{std::cos(around) * std::cos(rise), std::sin(around) * std::cos(rise), std::sin(rise)} * speed;
}

bool same(Target a, Target b) { return a.slot == b.slot && a.identity == b.identity; }

// The first of them goes through all, and those that are over are left out. More may be added meanwhile.
template <class T, class Step>
void each(std::vector<T>& all, Step step) {
    std::vector<T> now = std::move(all);
    all.clear();
    std::vector<T> kept;
    for (T& one : now) {
        if (step(one)) kept.push_back(one);
    }
    kept.insert(kept.end(), all.begin(), all.end());
    all = std::move(kept);
}
}  // namespace

void Shots::clear() {
    m_rockets.clear();
    m_mines.clear();
    m_seekers.clear();
    m_after.clear();
}

void Shots::fire(std::size_t level, Vec from, Vec way) {
    Rocket r;
    r.id = m_next++;
    r.level = std::min(level, kLevels - 1);
    r.at = r.before = from;
    r.way = unit(way);
    r.life = kRange / (kSpeed / kSecond);
    r.trail.fill(r.tail());
    m_rockets.push_back(r);
}

void Shots::tick(Vec hero, Vec eye, Field& field) {
    // What a rocket throws moves from the next tick on.
    m_after.clear();
    for (const Seeker& s : m_seekers) {
        if (s.target) m_after.push_back(s.target);
    }
    each(m_seekers, [&](Seeker& s) { return chase(s, field); });
    each(m_mines, [&](Mine& m) { return roll(m, field); });
    each(m_rockets, [&](Rocket& r) {
        Contact contact;
        const bool flies = fly(r, hero, field, contact);
        if (!flies && r.life > 0.0f) end(r, contact, eye, field);
        return flies;
    });
}

// False when it is over. Its life is above 0 then if it met something.
bool Shots::fly(Rocket& r, Vec hero, Field& field, Contact& contact) {
    const auto gone = [&r] {
        r.life = 0.0f;
        return false;
    };
    r.before = r.at;
    r.at = r.at + r.way * (kSpeed / kSecond * m_ticks);
    if (!in_level(r.at)) return gone();
    for (std::size_t i = 3; i > 0; --i) r.trail[i] = r.trail[i - 1];
    r.trail[0] = r.tail();
    ++r.ticks;
    field.flew(r);
    Vec ground;
    if (field.ground(r.at, r.at - kUp * kClearance, ground)) r.at = ground + kUp * kClearance;
    if (field.shot(r.before, r.at, contact)) {
        r.at = contact.point;
        r.life = std::max(r.life, 1.0f);
        return false;
    }
    r.life -= m_ticks;
    // Half a tick of slack: added-up ticks are never exactly the whole.
    if (r.life <= 0.5f * m_ticks || length(r.at - hero) > kRange) return gone();
    return true;
}

// Where a rocket met something: its hit, its blast, and what comes out of it.
void Shots::end(const Rocket& r, const Contact& contact, Vec eye, Field& field) {
    if (contact.moby >= 0) field.hit(contact.moby, kDirectHit, m_balance->damage[r.level], r.at, r.way);
    for (const Near& n : field.near(r.at, kBlastReach)) {
        const Vec away = n.place - r.at;
        field.hit(n.target.slot, kSplashHit, m_balance->blast, r.at, unit({away.x, away.y, 0.0f}, {}) + kUp * 3.0f);
    }
    field.burst(r, contact);
    if (r.level == 0) return;
    if (r.level + 1 < kLevels) {
        const bool heavy = r.level == 3;
        for (int i = 0; i < (r.level == 1 ? 4 : 6); ++i) {
            const float around = m_random.between(-kPi, kPi);
            const float rise = heavy ? m_random.between(0.6981317f, 1.3089969f) : m_random.between(0.87266463f, 1.5707964f);
            throw_mine(r.level, r.at, from_angles(m_random.between(4.0f, heavy ? 12.0f : 9.0f), around, rise), i);
        }
        return;
    }
    Vec at = contact.point + unit(contact.normal, {});
    const float heading = std::atan2(eye.y - r.at.y, eye.x - r.at.x);
    for (int i = 0; i < 7; ++i) {
        const float way = heading + m_random.either_way(0.0f, kEightyDegrees);
        const Vec velocity = {std::cos(way) * m_random.between(0.1f, 0.2f) * kSecond, std::sin(way) * m_random.between(0.1f, 0.2f) * kSecond,
                              m_random.between(-0.5f, 8.0f)};
        // Each is off the one before it.
        at = at + Vec{m_random.between(-0.4f, 0.4f), m_random.between(-0.4f, 0.4f), m_random.between(-0.4f, 0.4f)};
        const float speed = m_random.between(1.0f, 3.0f), most = m_random.between(15.0f, 20.0f);
        send_seeker(r.level, at, velocity, speed, most, m_random.between(0.7f, 0.9f));
    }
}

// bouncer_bomblet_spawn
void Shots::throw_mine(std::size_t level, Vec at, Vec velocity, int index) {
    if (m_mines.size() >= kMostMines) return;
    Mine m;
    m.id = m_next++;
    m.at = at;
    m.velocity = velocity;
    m.level = level;
    m.heavy = level == 3;
    m.life = m_random.between(kMineLifeMin, kMineLifeMax);
    m.arm = kMineArm + static_cast<float>(index);
    const Vec a = from_angles(1.0f, m_random.between(-kPi, kPi), m_random.between(-kPi / 2.0f, kPi / 2.0f));
    const Vec b = turned(unit(cross(kUp, a), {0.0f, 1.0f, 0.0f}), a, m_random.between(-kPi, kPi));
    m.axes = {a, b, cross(a, b)};
    m.spin_axis = b;
    m.spin = m_random.between(0.052359883f, 0.104719765f);
    m_mines.push_back(m);
}

bool Shots::roll(Mine& m, Field& field) {
    Sweep sweep;
    sweep.from = m.at;
    sweep.to = m.at + m.velocity * (m_ticks / kSecond);
    sweep.velocity = m.velocity - kUp * (kGravity * kSecond * m_ticks);
    sweep.radius = m.heavy ? kHeavySize : kMineSize;
    sweep.keep = kMineKeep;
    const Swept swept = field.sweep(sweep);
    m.at = swept.hit ? swept.at : sweep.to;
    m.velocity = swept.hit ? swept.velocity : sweep.velocity;
    for (Vec& axis : m.axes) axis = turned(axis, m.spin_axis, m.spin * m_ticks);
    m.quiet -= m_ticks;
    if (swept.hit) {
        const Vec normal = swept.normal, rising = normal * dot(normal, m.velocity), along = m.velocity - rising;
        for (const Near& n : field.near(m.at, kNotices)) {
            if (!n.enemy || !n.drawn) continue;
            // As fast along the surface as before, but towards it.
            const float speed = length(along);
            if (speed > 0.0f) {
                const Vec to = n.aim - m.at;
                m.velocity = unit(to - normal * dot(to, normal), {}) * std::max(speed, kSlowest * kSecond) + rising;
            }
            break;
        }
        m.spin_axis = unit(cross({m.velocity.x, m.velocity.y, 0.0f}, normal), m.spin_axis);
        m.spin = m_random.between(0.0523598827f, 0.104719765f);
        // Lying still it touches the ground each tick. Only what can be heard as a bounce is one here.
        if (m.quiet <= 0.0f && std::fabs(dot(normal, sweep.velocity)) > 1.0f) {
            field.bounced(m);
            m.quiet = kQuiet;
        }
    }
    if (!in_level(m.at)) return false;
    bool over = false;
    m.life -= m_ticks;
    if (m.life <= 0.0f || (swept.hit && material_class(swept.surface) != 0)) {
        over = true;
    } else if (m.arm <= 0.0f) {
        const std::vector<Near> near = field.near(m.at, m.heavy ? kHeavySetOff : kSetOff);
        if (!near.empty()) {
            // One alone is hurt, whatever else is there.
            field.hit(near.front().target.slot, kDirectHit, m_balance->damage[m.level] * kMineDamage, m.at, m.velocity);
            over = true;
        }
    } else {
        m.arm -= m_ticks;
    }
    if (over) field.burst(m);
    return !over;
}

// small_missile_spawn
void Shots::send_seeker(std::size_t level, Vec at, Vec velocity, float speed, float most, float faster) {
    if (m_seekers.size() >= kMostSeekers) return;
    Seeker s;
    s.id = m_next++;
    s.at = at;
    s.velocity = unit(velocity) * speed;
    s.level = level;
    s.speed = speed, s.most = most, s.faster = faster;
    s.life = kSeekerLife;
    s.front = unit(velocity);
    s.side = unit(cross(s.front, kUp), {0.0f, 1.0f, 0.0f});
    s.up = cross(s.side, s.front);
    s.weave_rate = m_random.either_way(3.0f, 5.0f);
    s.weave = m_random.between(-kPi, kPi);
    s.trail.fill(s.tail());
    m_seekers.push_back(s);
}

// Its target is gone, or it never had one: the enemy that the fewest others go for, the nearest of those.
// RAC2-adjusted: RAC3 has one small rocket to an enemy and each look only once, so the rest fly off into the sky.
void Shots::look_for_target(Seeker& s, Field& field) {
    s.target = {};
    s.look_wait -= m_ticks;
    if (s.look_wait > 0.0f) return;
    s.look_wait = kLooksEvery;
    std::ptrdiff_t fewest = 0;
    for (const Near& n : field.near(s.at, s.age >= kLooksOnFrom ? kLooksOn : kLooks)) {
        if (!n.enemy) continue;
        const auto others = std::count_if(m_after.begin(), m_after.end(), [&](Target t) { return same(t, n.target); });
        if (!s.target || others < fewest) s.target = n.target, fewest = others;
    }
    if (s.target) m_after.push_back(s.target);
}

bool Shots::chase(Seeker& s, Field& field) {
    s.age += m_ticks;
    Vec aim;
    if (!s.target || !field.follow(s.target, aim)) look_for_target(s, field);
    const Vec before = s.at;
    s.front = unit(s.velocity, s.front);
    s.side = unit(cross(s.front, kUp), s.side);
    s.up = cross(s.side, s.front);
    // RAC3 turns the rate into radians once more than the angle, so it hardly weaves at all.
    constexpr float kDegree = 0.017453292f;
    s.weave = std::remainder(s.weave + s.weave_rate * kDegree * m_ticks, 2.0f * kPi);
    s.velocity = turned(turned(s.velocity, s.side, s.weave * kDegree * m_ticks), s.up, s.weave * kDegree * m_ticks);
    s.at = s.at + s.velocity * (m_ticks / kSecond);
    s.life -= m_ticks;
    if (s.life <= 0.0f || !in_level(s.at)) return false;
    if (s.age >= kSeekerBlind) {
        Sweep sweep;
        sweep.from = before, sweep.to = s.at, sweep.velocity = s.velocity;
        sweep.radius = kSeekerSize;
        sweep.flags = 0x10;
        if (const Swept met = field.sweep(sweep); met.hit) {
            s.at = met.at;
            for (const Near& n : field.near(s.at, kSeekerReach)) {
                field.hit(n.target.slot, kSplashHit, m_balance->damage[s.level] * kSeekerDamage, s.at, s.velocity);
            }
            field.burst(s);
            return false;
        }
    }
    s.velocity = unit(s.velocity, s.front) * std::min(s.speed, s.most);
    s.speed += s.faster * m_ticks;
    if (s.target && field.follow(s.target, aim)) steer(s, aim);
    field.flew(s, length(s.at - before));
    s.wander_b = std::remainder(s.wander_b + m_random.between(0.01f, 0.1f) * m_ticks, 2.0f * kPi);
    s.wander_a = std::remainder(s.wander_a - m_random.between(0.025f, 0.25f) * m_ticks, 2.0f * kPi);
    s.trail_wait -= m_ticks;
    if (s.trail_wait <= 0.0f) {
        for (std::size_t i = 3; i > 0; --i) s.trail[i] = s.trail[i - 1];
        s.trail[0] = s.tail();
        s.trail_wait = 2.0f;
    }
    return true;
}

// Turns it towards `aim`, wandering around it, as a spring would (func_L01_0044C3C0 with camera_angle_spring).
void Shots::steer(Seeker& s, Vec aim) {
    const float away = length(aim - s.at), d = away < kSeekerSize ? 0.0f : away;
    aim.y += std::sin(s.wander_b) * std::min(d * 0.749f, 0.749f);
    aim.x -= std::cos(s.wander_b) * std::min(d * 0.751f, 0.751f);
    aim.z += (std::sin(s.wander_a) + 1.0f) * std::min(d * 0.5f, 0.5f);
    const Vec to = aim - s.at, way = unit(s.velocity, s.front), wanted = unit(to, way);
    const float angle = std::acos(std::clamp(dot(way, wanted), -1.0f, 1.0f));
    if (angle < 1e-4f) return;
    const bool there = length(to) < kSeekerSize && angle < kPi / 2.0f;
    s.turn += ((there ? 0.5f : 0.03f) * angle - (there ? 1.0f : 0.2f) * s.turn) * m_ticks;
    s.turn = std::clamp(s.turn, -angle, angle);
    // Right behind it, it goes round level.
    const Vec axis = angle > 2.8797932f ? kUp : unit(cross(way, wanted), kUp);
    s.velocity = turned(s.velocity, axis, std::min(s.turn * m_ticks, angle));
}

}  // namespace rac3::annihilator
