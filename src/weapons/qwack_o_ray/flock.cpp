// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/qwack_o_ray/flock.hpp"

#include <algorithm>
#include <array>
#include <cmath>

#include "shared/approach.hpp"

namespace rac3::qwack_o_ray {

namespace {
constexpr float kPi = 3.1415927f, kDegree = 0.017453292f;
constexpr Vec kUp = {0.0f, 0.0f, 1.0f};

// The ticks each movement of the three classes takes at 60 a second.
constexpr std::array<std::array<float, 7>, 3> kTakes = {{{60.0f, 120.0f, 90.0f, 40.0f, 40.0f, 1.0f, 1.0f},
                                                         {62.0f, 122.0f, 92.0f, 40.0f, 40.0f, 1.0f, 1.0f},
                                                         {48.0f, 180.0f, 22.0f, 22.0f, 56.0f, 1.0f, 14.0f}}};
constexpr float kLays = 30.0f;        // into movement 2: its frame 15
constexpr int kPlainLife = 1400, kIdle = 600;
constexpr float kNear = 2.0f;         // the hero
constexpr float kStroll = 0.75f, kStrollGain = 0.0005555555690079927f;  // units a second, and a tick a tick
constexpr float kRun = 2.5f, kRunnerStroll = 0.25f;
constexpr float kBody = 0.45f, kStepUp = 0.75f, kStepDown = 1.0f, kSteep = 0.5f;
constexpr float kDrop = 40.0f;        // how far below an enemy its duck looks for the ground
constexpr float kBlastReach = 3.0f, kPeckReach = 2.0f, kFifth = 0.2f;
constexpr int kAppears = 60, kMostPecks = 11;

constexpr float kEggGravity = 0.004055556f, kEggDrag = 0.995f, kEggRadius = 0.0075f, kEggKeep = 0.89f;
constexpr float kEggStops = 0.008333334f;  // units a tick
constexpr float kEggReach = 2.0f, kEggSees = 7.0f, kEggLeast = 4.0f;
constexpr int kEggArms = 70;

Vec ahead(float heading) { return {std::cos(heading), std::sin(heading), 0.0f}; }
float way_to(Vec from, Vec to) { return std::atan2(to.y - from.y, to.x - from.x); }
float flat_distance(Vec a, Vec b) { return std::hypot(a.x - b.x, a.y - b.y); }
float apart(float a, float b) { return std::fabs(std::remainder(a - b, 2.0f * kPi)); }

// vec_spring.
void spring(Vec& at, Vec goal, float& speed, float gain, float brake, float most) {
    const Vec way = goal - at;
    float gone = 0.0f;
    ease(gone, speed, length(way), gain, brake, most);
    at = at + unit(way, {}) * gone;
}
}  // namespace

Vec place_beside(const Master& m) {
    constexpr float kAngle = 72.0f * kDegree;
    return m.at - m.forward + (m.side * std::cos(kAngle) + m.up * std::sin(kAngle)) * (m.looks ? 0.8f : 2.0f);
}

void Flock::clear() { m_ducks.clear(), m_eggs.clear(), m_events.clear(); }

void Flock::hatch(Vec at, std::size_t level, Field& field) {
    const bool blitzer = level + 1 == kLevels && std::none_of(m_ducks.begin(), m_ducks.end(), [](const Duck& d) { return d.kind == Kind::Blitzer; });
    if (m_ducks.size() >= kMostDucks) {
        // duck_list_add ends any one of them. Here the oldest, and never the Blitzer.
        const auto old = std::find_if(m_ducks.begin(), m_ducks.end(), [](const Duck& d) { return d.kind != Kind::Blitzer; });
        m_events.push_back({FlockEvent::Kind::DuckEnds, old->at, Kind::Plain, m_ducks.size()});
        field.cry(Cry::Ends, false, old->at);
        m_ducks.erase(old);
    }
    Duck d;
    d.id = m_next++;
    d.kind = blitzer ? Kind::Blitzer : level >= 3 ? Kind::Runner : Kind::Plain;
    d.at = at;
    d.heading = m_random.between(-kPi, kPi);
    if (blitzer) {
        d.doing = Doing::Appears, d.clip = 1;
        d.life = m_pace.ticks(kAppears);
        d.bobs = m_pace.a_tick(m_random.between(75.0f, 200.0f) * kDegree);
    } else {
        d.pace = d.kind == Kind::Plain ? m_random.between(0.85f, 1.15f) : 1.0f;
        d.life = m_pace.ticks(kPlainLife), d.wait = m_pace.ticks(kIdle);
        d.egg_wait = m_pace.ticks(m_random.whole(60, 120));
    }
    m_events.push_back({FlockEvent::Kind::Hatches, at, d.kind, m_ducks.size()});
    m_ducks.push_back(d);
}

// ---- what they all do ----

void Flock::move(Duck& d, int clip, float pace) { d.clip = clip, d.moved = 0.0f, d.pace = pace; }

bool Flock::advance(Duck& d) const {
    const float takes = kTakes[static_cast<std::size_t>(d.kind)][static_cast<std::size_t>(d.clip)];
    d.moved += d.pace * (m_pace.pal ? 1.2f : 1.0f);
    if (d.moved < takes) return false;
    d.moved = std::fmod(d.moved, takes);
    return true;
}

void Flock::turn(Duck& d, float goal, float gain, float most) const {
    const auto a_tick_a_tick = [&](float degrees) { return m_pace.a_tick(m_pace.a_tick(degrees * kDegree)); };
    turn_to(d.heading, d.turning, goal, a_tick_a_tick(gain), a_tick_a_tick(90.0f), m_pace.a_tick(most * kDegree));
}

bool Flock::walk(Duck& d, float far, Field& field) const {
    const Vec way = ahead(d.heading), chest = d.at + kUp * 0.5f;
    Contact met;
    if (field.meets(chest, chest + way * (far + kBody), met) && (met.moby >= 0 || unit(met.normal).z < kSteep)) return false;
    const Vec to = d.at + way * far;
    if (!field.wall(to + kUp * kStepUp, to - kUp * kStepDown, met) || unit(met.normal, kUp).z < kSteep) return false;
    d.at = met.point;
    return true;
}

bool Flock::grounded(Duck& d, Field& field) const {
    Contact ground;
    if (!field.wall(d.at + kUp * 0.5f, d.at - kUp * kDrop, ground)) return false;
    d.at.z = ground.point.z;
    return d.age % 8 != 1 || !field.hazard(d.at);
}

void Flock::lay(Duck& d, float high) {
    d.egg_wait = m_pace.ticks(m_random.whole(60, 120));
    if (m_eggs.size() >= kMostEggs) return;
    Egg e;
    e.id = m_next++;
    e.at = d.at + kUp * high;
    const float heading = d.heading + m_random.between(160.0f, 200.0f) * kDegree, rise = m_random.between(10.0f, 50.0f) * kDegree;
    e.velocity = (ahead(heading) * std::cos(rise) + kUp * std::sin(rise)) * m_pace.a_tick(m_random.between(2.0f, 5.0f));
    const float x = m_random.between(-kPi, kPi), y = m_random.between(-kPi, kPi), z = m_random.between(-kPi, kPi);
    const auto any = [&](Vec v) { return turned(turned(turned(v, {1.0f, 0.0f, 0.0f}, x), {0.0f, 1.0f, 0.0f}, y), kUp, z); };
    e.x = any({1.0f, 0.0f, 0.0f}), e.y = any({0.0f, 1.0f, 0.0f}), e.z = any(kUp);
    e.axis = e.y, e.spin = m_pace.a_tick(m_random.between(150.0f, 300.0f) * kDegree);
    e.fuse = m_pace.ticks(m_random.whole(360, 500)), e.arms = m_pace.ticks(kEggArms);
    m_eggs.push_back(e);
}

void Flock::end(const Duck& d, std::size_t level, const Balance& balance, Field& field) {
    m_events.push_back({FlockEvent::Kind::DuckEnds, d.at, d.kind, m_ducks.size()});
    field.cry(d.kind == Kind::Blitzer ? Cry::Peck : Cry::Ends, d.kind != Kind::Plain, d.at);
    if (d.kind != Kind::Plain) field.hurt_around(d.at, kBlastReach, balance.damage[level] * kFifth);
}

// target_search_level with target_l01_score.
const Foe* Flock::search(Vec from, float likes, float range, Field& field) const {
    const Foe* best = nullptr;
    float least = 1e8f;
    for (const Foe& f : field.foes()) {
        const float far = length(f.place - from);
        if (f.breakable || far > range) continue;
        const float score = far * (1.0f + apart(way_to(from, f.place), likes));
        if (score < least) least = score, best = &f;
    }
    return best;
}

// ---- V1 to V3's ----

bool Flock::plain(Duck& d, std::size_t level, const Master& master, Field& field) {
    if (--d.life <= 0 || !grounded(d, field)) return false;
    const float before = d.moved;
    const bool over = advance(d), near = flat_distance(d.at, master.at) < kNear;
    const auto strolls = [&] {
        approach(d.speed, m_pace.a_tick(kStroll), m_pace.gravity(kStrollGain));
        if (walk(d, d.speed, field)) return true;
        d.speed = 0.0f;
        turn(d, d.heading + kPi * 0.99f, 80.0f, 45.0f);
        return false;
    };
    switch (d.doing) {
    case Doing::Stands:
        d.speed = 0.0f;
        if (d.clip == 2) {
            // V1's only stand there. From V2 on they lay eggs.
            if (before < kLays && d.moved >= kLays && level >= 1 && level < 4) {
                field.cry(Cry::Quack, false, d.at);
                lay(d, 0.75f);
            }
            turn(d, d.heading + kPi * 0.99f, 70.0f, 90.0f);
        }
        if (over || d.clip > 2) {
            const float which = m_random.between(0.0f, 100.0f);
            move(d, which < 20.0f ? 0 : which < 40.0f ? 1 : 2, d.pace);
        }
        if (near) {
            d.doing = Doing::Flees;
            move(d, 3, 0.75f);
        } else if (--d.wait <= 0) {
            if (m_random.coin()) {
                d.doing = Doing::Wanders, d.wait = m_pace.ticks(m_random.whole(400, 600));
                move(d, 3, 0.75f);
            } else {
                d.doing = Doing::Idles, d.wait = m_pace.ticks(m_random.whole(180, 360));
                move(d, 4, d.pace);
            }
        }
        break;
    case Doing::Idles:
        if (--d.wait <= 0) {
            d.doing = Doing::Stands, d.wait = m_pace.ticks(m_random.whole(120, 600));
            move(d, m_random.whole(0, 1), d.pace);
        }
        break;
    case Doing::Wanders:
        if (near) d.doing = Doing::Flees;
        if (--d.wait <= 0) {
            d.doing = Doing::Stands, d.wait = m_pace.ticks(m_random.whole(400, 600)), d.pace = 1.0f;
        }
        turn(d, d.heading + m_random.between(-45.0f, 45.0f) * kDegree, 30.0f, 45.0f);
        strolls();
        break;
    default:
        if (!near) {
            d.doing = Doing::Stands, d.pace = 1.0f;
            break;
        }
        turn(d, d.heading + m_random.between(-30.0f, 30.0f) * kDegree, 30.0f, 45.0f);
        if (strolls() && apart(way_to(master.at, d.at), d.heading) > 30.0f * kDegree) turn(d, way_to(master.at, d.at), 80.0f, 45.0f);
        break;
    }
    return true;
}

// ---- V4's ----

bool Flock::runner(Duck& d, const Master& master, Field& field) {
    if (!grounded(d, field)) return false;
    const bool over = advance(d), near = flat_distance(d.at, master.at) < kNear;
    const float away = way_to(master.at, d.at);
    // A tick of running at its target. False when it is there, or something is in its way.
    const auto runs = [&] {
        turn(d, way_to(d.at, d.target_at), 45.0f, 60.0f);
        for (const Foe& f : field.foes()) {
            if (!f.breakable && length(f.centre - (d.at + kUp * 0.5f)) < f.radius * 0.5f + 0.6f) return false;
        }
        return walk(d, m_pace.a_tick(kRun), field);
    };
    const auto looks = [&] {
        const Foe* const f = search(d.at, 90.0f * kDegree, 999.0f, field);
        if (f != nullptr) d.target = f->target, d.target_at = f->place;
        return f != nullptr;
    };
    switch (d.doing) {
    case Doing::Stands:
        if (over) {
            const float which = m_random.between(0.0f, 100.0f);
            if (which < 40.0f) {
                move(d, which < 10.0f ? 0 : which < 20.0f ? 1 : 2);
            } else if (looks()) {
                d.doing = Doing::Runs;
                move(d, 4);
                break;
            }
        }
        if (near) {
            d.doing = Doing::Flees;
            move(d, 4);
        } else if (--d.wait <= 0) {
            const bool wanders = m_random.coin();
            d.doing = wanders ? Doing::Wanders : Doing::Idles;
            d.wait = m_pace.ticks(wanders ? m_random.whole(400, 600) : m_random.whole(180, 360));
            move(d, wanders ? 3 : 4);
        }
        break;
    case Doing::Runs: {
        Vec aim;
        if (!field.follow(d.target, aim)) {
            if (looks()) break;
            d.doing = Doing::Stands;
            move(d, 0);
            break;
        }
        d.target_at = aim;
        if (--d.egg_wait <= 0) {
            field.cry(Cry::Quack, true, d.at);
            lay(d, 0.2f);
        }
        return runs();
    }
    case Doing::Idles:
        if (--d.wait <= 0) {
            d.doing = Doing::Stands, d.wait = m_pace.ticks(m_random.whole(120, 600));
            move(d, m_random.whole(0, 1));
        }
        break;
    case Doing::Wanders:
        if (near) {
            d.doing = Doing::Flees;
            move(d, 4);
        }
        if (--d.wait <= 0) {
            d.doing = Doing::Stands, d.wait = m_pace.ticks(m_random.whole(400, 600));
        }
        turn(d, d.heading + m_random.between(-30.0f, 30.0f) * kDegree, 30.0f, 45.0f);
        if (!walk(d, m_pace.a_tick(kRunnerStroll), field)) turn(d, d.heading + m_random.between(20.0f, 135.0f) * kDegree, 80.0f, 45.0f);
        break;
    default:
        // Startled by the hero it goes for an enemy too, without eggs.
        if (looks()) return runs();
        if (apart(away, d.heading) > 30.0f * kDegree) turn(d, away, 80.0f, 45.0f);
        if (!near) {
            d.doing = Doing::Stands;
            move(d, 0);
        }
        break;
    }
    return true;
}

// ---- V5's ----

bool Flock::blitzer(Duck& d, std::size_t level, const Balance& balance, const Master& master, Field& field) {
    const Vec home = place_beside(master);
    const bool over = advance(d);
    if (d.quiet > 0) --d.quiet;
    Contact met;
    const auto returns = [&] {
        d.doing = Doing::Returns, d.target = {};
        move(d, 3);
    };
    const auto looks = [&] {
        const Foe* const f = search(d.at, 60.0f * kDegree, 30.0f, field);
        d.target = {};
        if (f == nullptr) return false;
        if (field.wall(d.at, f->aim, met)) {
            returns();
            return false;
        }
        d.target = f->target;
        return true;
    };
    d.bob = std::remainder(d.bob + d.bobs, 2.0f * kPi);
    d.at.z += std::sin(d.bob) * (d.doing == Doing::Attacks ? m_random.between(0.01f, 0.03f) : m_random.between(0.0025f, 0.0075f));

    switch (d.doing) {
    case Doing::Appears:
        if (--d.life <= 0) {
            d.doing = Doing::Returns;
            move(d, 2);
        }
        break;
    case Doing::Attacks: {
        Vec aim;
        if (!d.target || !field.follow(d.target, aim)) {
            returns();
            break;
        }
        const float far = length(aim - d.at);
        spring(d.at, aim, d.speed, m_pace.gravity(0.00111111114f), m_pace.gravity(0.00111111114f), m_pace.a_tick(13.0f));
        turn_to(d.heading, d.turning, way_to(d.at, aim), 0.25f * kDegree, 0.25f * kDegree, m_pace.a_tick(900.0f * kDegree));
        if (far * far >= 0.75f) break;
        if (d.quiet == 0) {
            d.quiet = 10;
            field.cry(Cry::Peck, true, d.at);
        }
        field.peck(d.at, kPeckReach, balance.damage[level] * kFifth);
        if (++d.pecks >= kMostPecks) return false;
        looks();
        break;
    }
    case Doing::Returns: {
        constexpr float kSlow = 0.000277777785f;
        spring(d.at, home, d.speed, m_pace.gravity(m_random.between(3.0f, 4.0f) * kSlow), m_pace.gravity(m_random.between(2.0f, 3.0f) * kSlow),
               m_pace.a_tick(m_random.between(6.0f, 8.0f)));
        turn_to(d.heading, d.turning, way_to(d.at, master.at), 0.5f * kDegree, 0.5f * kDegree, 30.0f * kDegree);
        if (d.clip == 2 && (over || d.moved >= 18.0f)) move(d, 3);
        if (flat_distance(d.at, home) < 0.5f) {
            d.doing = Doing::Hovers;
            if (d.clip != 3) move(d, 3);
        }
        break;
    }
    default: {
        if (looks()) {
            d.doing = Doing::Attacks;
            move(d, 5);
            break;
        }
        if (d.doing != Doing::Hovers) break;
        const float off = dot(d.at - master.at, d.at - master.at);
        Vec to = d.at;
        float speed = d.speed;
        if (off > 20.0f) {
            spring(to, home, speed, m_pace.gravity(0.00111111114f), m_pace.gravity(0.00111111114f), m_pace.a_tick(10.0f));
        } else {
            constexpr float kSlow = 0.000277777785f;
            spring(to, home, speed, m_pace.gravity(m_random.between(0.5f, 1.0f) * kSlow), m_pace.gravity(m_random.between(0.5f, 1.0f) * kSlow),
                   m_pace.a_tick(m_random.between(3.0f, 6.0f)));
        }
        // Far behind it goes through walls.
        if (off > 50.0f || !field.wall(d.at, d.at + unit(to - d.at, {}) * 0.2f, met)) d.at = to, d.speed = speed;
        if (length(d.at - home) < 0.1f) {
            const float gain = m_pace.a_tick(m_pace.a_tick(400.0f * kDegree));
            turn_to(d.heading, d.turning, std::atan2(master.forward.y, master.forward.x), gain, gain, m_pace.a_tick(400.0f * kDegree));
        } else {
            turn_to(d.heading, d.turning, way_to(d.at, home), 0.25f * kDegree, 0.25f * kDegree, m_pace.a_tick(900.0f * kDegree));
        }
        break;
    }
    }
    // He was taken elsewhere in the level.
    if (length(d.at - home) > 80.0f) d.at = home, d.speed = 0.0f;
    return true;
}

// ---- the eggs ----

bool Flock::step(Egg& e, std::size_t level, const Balance& balance, Field& field) {
    const Vec from = e.at;
    e.velocity = e.velocity * kEggDrag;
    e.velocity.z -= m_pace.gravity(kEggGravity);
    const Swept met = field.sweep({from, from + e.velocity, e.velocity, kEggRadius, m_pace.pal ? (kEggKeep - 1.0f) * 1.2f + 1.0f : kEggKeep, 0});
    e.at = met.hit ? met.at : from + e.velocity;
    e.x = turned(e.x, e.axis, e.spin), e.y = turned(e.y, e.axis, e.spin);
    e.x = unit(e.x), e.y = unit(e.y - e.x * dot(e.x, e.y), {0.0f, 1.0f, 0.0f}), e.z = cross(e.x, e.y);
    if (met.hit) {
        e.velocity = met.velocity;
        if (level >= 2) {
            const Foe* near = nullptr;
            float least = kEggSees;
            for (const Foe& f : field.foes()) {
                const float far = length(f.place - e.at);
                if (!f.breakable && far < least) least = far, near = &f;
            }
            const float flat = std::hypot(e.velocity.x, e.velocity.y);
            if (near != nullptr && flat > 0.0f) {
                const Vec way = unit({near->aim.x - e.at.x, near->aim.y - e.at.y, 0.0f}, {});
                const float fast = std::max(flat, m_pace.a_tick(kEggLeast));
                e.velocity = {way.x * fast, way.y * fast, e.velocity.z};
            }
        }
        // It rolls the way it goes, faster with more of its fuse left.
        e.axis = unit(Vec{-e.velocity.y, e.velocity.x, 0.0f}, e.axis);
        e.spin = m_pace.a_tick((static_cast<float>(e.fuse) + 1.0f) * kDegree);
        field.cry(Cry::Bounce, false, e.at);
        if (length(e.velocity) <= kEggStops) e.fuse = 0;
    }
    bool bursts = --e.fuse <= 0 || (met.hit && material_class(met.surface) != 0);
    if (!bursts && e.arms > 0) {
        --e.arms;
    } else if (!bursts) {
        for (const Foe& f : field.foes()) {
            if (length(f.centre - e.at) > kEggReach + f.radius) continue;
            field.hurt(f.target.slot, balance.damage[level], e.at, unit(e.velocity, kUp));
            bursts = true;
            break;
        }
    }
    if (!bursts) return true;
    field.cry(Cry::Burst, false, e.at);
    m_events.push_back({FlockEvent::Kind::EggBursts, e.at, Kind::Plain, 0});
    return false;
}

void Flock::step(std::size_t level, const Balance& balance, const Master& master, Field& field) {
    for (std::size_t i = 0; i < m_ducks.size();) {
        Duck& d = m_ducks[i];
        ++d.age;
        const bool goes_on = d.kind == Kind::Plain    ? plain(d, level, master, field)
                             : d.kind == Kind::Runner ? runner(d, master, field)
                                                      : blitzer(d, level, balance, master, field);
        if (goes_on) {
            ++i;
            continue;
        }
        end(d, level, balance, field);
        m_ducks.erase(m_ducks.begin() + static_cast<std::ptrdiff_t>(i));
    }
    for (std::size_t i = 0; i < m_eggs.size();) {
        if (step(m_eggs[i], level, balance, field)) {
            ++i;
        } else {
            m_eggs.erase(m_eggs.begin() + static_cast<std::ptrdiff_t>(i));
        }
    }
}

}  // namespace rac3::qwack_o_ray
