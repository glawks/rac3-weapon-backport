// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/disc_blade/discs.hpp"

#include <algorithm>
#include <cmath>

namespace rac3::disc_blade {

namespace {
constexpr float kPi = 3.1415927f, kDegree = 0.017453292f;
constexpr float kSpin = 60.0f * kDegree, kTilt = 2.0f * kDegree;  // a tick
constexpr float kHoming = 0.1f;                                   // units a tick a tick
constexpr float kFirstScale = 0.0225f, kScale = 0.035f, kGrowth = 0.001f;
constexpr float kLevelStart = 2.0f, kLevelEnd = 1021.0f;
constexpr float kLeaveBehind = 81.0f, kLeaveSooner = 50.0f;  // units from the hero

bool same(Target a, Target b) { return a.slot == b.slot && a.identity == b.identity; }

Vec with_length(Vec v, float to) { return unit(v, {}) * to; }

// vec_reflect: one that already leaves the surface stays as it is.
Vec reflected(Vec v, Vec normal) {
    const Vec n = unit(normal, {});
    const float into = dot(v, n);
    return into < 0.0f ? v - n * (2.0f * into) : v;
}

bool outside(Vec p) {
    const auto off = [](float x) { return x < kLevelStart || x > kLevelEnd; };
    return off(p.x) || off(p.y) || off(p.z);
}

// Its axes and the level part of its way, from its velocity.
void face(Disc& d, Vec hero_side) {
    d.forward = unit(d.velocity);
    d.normal = unit(cross(hero_side, d.forward), {0.0f, 0.0f, 1.0f});
    d.side = cross(d.normal, d.forward);
    d.flat = unit({d.velocity.x, d.velocity.y, 0.0f}, d.forward);
}
}  // namespace

Disc& Discs::add(std::size_t level, Vec from, Vec velocity, Target target) {
    Disc d;
    d.id = ++m_last_id;
    d.level = level;
    d.position = d.before = from;
    d.velocity = velocity;
    d.phase = m_random.between(-kPi, kPi);
    d.other_way = m_random.coin();
    d.target = target;
    m_new.push_back(d);
    return m_new.back();
}

void Discs::launch(std::size_t level, Vec from, Vec velocity, Vec side, const Vec* camera_up, Target target) {
    Disc& d = add(level, from, velocity, target);
    face(d, side);
    if (camera_up != nullptr) {
        d.normal = unit(*camera_up);
        d.side = cross(d.normal, d.forward);
    } else {
        // On its edge.
        d.side = turned(d.side, d.forward, kPi / 2.0f);
        d.normal = turned(d.normal, d.forward, kPi / 2.0f);
    }
    m_all.push_back(d);
    m_new.clear();
}

void Discs::clear() {
    m_all.clear();
    m_new.clear();
    m_claims.clear();
}

int Discs::last_level_discs() const {
    const auto last = [](const Disc& d) { return d.level >= 4; };
    return static_cast<int>(std::count_if(m_all.begin(), m_all.end(), last) + std::count_if(m_new.begin(), m_new.end(), last));
}

bool Discs::claimed(Target enemy) const {
    return std::any_of(m_claims.begin(), m_claims.end(), [&](const Claim& c) { return same(c.enemy, enemy); });
}

void Discs::tick(Vec hero, Vec hero_side, bool aiming, std::size_t level, float damage, Arena& arena) {
    ++m_ticks;
    for (std::size_t i = 0; i < m_all.size();) {
        Disc& d = m_all[i];
        if (d.over) {
            arena.burst(d);
            // V1's and V2's blast does 1, and V3's nothing.
            if (d.level >= 3) {
                arena.hurt(d.position, 4.0f, damage * 0.5f, {}, {});
            } else if (d.level < 2) {
                arena.hurt(d.position, 0.75f, 1.0f, {}, {});
            }
            m_claims.clear();  // everybody's, as in RAC3
            m_all.erase(m_all.begin() + static_cast<std::ptrdiff_t>(i));
            continue;
        }
        fly(d, hero, hero_side, aiming, level, damage, arena);
        ++i;
    }
    // Those split off begin to fly in the next tick.
    m_all.insert(m_all.end(), m_new.begin(), m_new.end());
    m_new.clear();
}

void Discs::fly(Disc& d, Vec hero, Vec hero_side, bool aiming, std::size_t level, float damage, Arena& arena) {
    if (d.target && same(d.target, d.through)) d.target = {};
    d.forward = turned(d.forward, d.normal, kSpin);
    d.side = turned(d.side, d.normal, kSpin);
    if (d.scale <= (d.level > 0 ? kScale : kFirstScale)) d.scale += kGrowth;
    const float tilt = d.other_way ? -kTilt : kTilt;
    for (Vec* const axis : {&d.forward, &d.side, &d.normal}) *axis = unit(turned(*axis, d.flat, tilt));

    Vec aim;
    if (d.target && !arena.chase(d.target, aim)) d.target = {};
    d.before = d.position;
    d.position = d.position + d.velocity;
    if (d.target) {
        d.velocity = with_length(d.velocity + with_length(aim - d.position, kHoming), kSpeed);
    } else if (d.level < 4 && !aiming && d.age < m_pace.fall_ticks) {
        d.velocity.z -= m_pace.fall;
    }
    const float away = length(d.position - hero);
    if (outside(d.position) || away > kLeaveBehind) d.over = true;
    const bool many = d.splits >= 4 || last_level_discs() >= kMostSplit;
    if (many && ((m_ticks ^ d.id) & 15) == 0 && away > kLeaveSooner) d.over = true;
    ++d.age;

    // Each disc counts the claims of all down.
    for (Claim& c : m_claims) --c.ticks;
    m_claims.erase(std::remove_if(m_claims.begin(), m_claims.end(),
                                  [&](const Claim& c) {
                                      Vec ignored;
                                      return c.ticks <= 0 || !arena.chase(c.enemy, ignored);
                                  }),
                   m_claims.end());

    Meeting met;
    if (arena.meet(d.before, d.position, d.through, met)) meet(d, met, hero_side, level, damage, arena);
    if (d.age >= (d.level >= 3 ? m_pace.long_life : m_pace.life)) d.over = true;
}

void Discs::meet(Disc& d, const Meeting& met, Vec hero_side, std::size_t level, float damage, Arena& arena) {
    using Kind = Meeting::Kind;
    if (d.level < 2 && (met.kind == Kind::Enemy || met.kind == Kind::Breakable)) {
        d.position = met.point;
        d.over = true;
    } else {
        if (d.level < 2 || met.kind != Kind::Enemy) d.velocity = reflected(d.velocity, met.normal);
        if (d.level == 1) turn_to_next(d, false, arena);
        if (d.level >= 2) {
            d.through = met.moby;
            if (d.level >= 4 && last_level_discs() < kMostSplit) split(d, level, hero_side);
            turn_to_next(d, true, arena);
        }
        arena.glance(d, met);
        face(d, hero_side);
    }
    Vec normal;
    if (d.level < 2 && arena.wall(d.before, d.position, normal)) {
        // Off a wall it hurts nobody. V2's may have turned to an enemy behind it.
        d.velocity = reflected(d.velocity, normal);
    } else if (arena.hurt(d.position, kTouch, damage, unit(d.velocity), met.moby) && d.level < 2) {
        d.over = true;
    }
}

void Discs::split(Disc& d, std::size_t level, Vec hero_side) {
    const Vec off = {m_random.between(0.1f, 0.2f), m_random.between(0.1f, 0.2f), m_random.between(0.1f, 0.2f)};
    const Vec velocity = with_length(d.velocity + off, length(d.velocity));
    ++d.splits;
    const int odds = 1 << std::min((d.splits - 1) >> 1, 16);
    if (below(odds) == 0) {
        Disc& other = add(level, d.position, velocity, {});
        other.splits = d.splits;
        other.through = d.through;
        face(other, hero_side);
        other.side = turned(other.side, other.forward, kPi / 2.0f);
        other.normal = turned(other.normal, other.forward, kPi / 2.0f);
    }
    if (below(odds) != 0) d.over = true;
}

// At the first enemy near it, and from V3 on the first that none has turned to.
void Discs::turn_to_next(Disc& d, bool claims, Arena& arena) {
    std::vector<Target> near = arena.enemies(d.position, kNear);
    // The one it is in counts for RAC3 too. RAC3's order is not known (ball_damage is not decompiled); here that
    // one comes last, so that a disc goes on to another when there is any.
    std::stable_partition(near.begin(), near.end(), [&](Target t) { return !same(t, d.through); });
    for (const Target t : near) {
        Vec aim;
        if ((claims && claimed(t)) || !arena.chase(t, aim)) continue;
        if (claims) {
            if (m_claims.size() < kMostClaims) m_claims.push_back({t, kClaim});
            d.target = {};
        }
        d.velocity = with_length(aim - d.position, length(d.velocity));
        return;
    }
}

}  // namespace rac3::disc_blade
