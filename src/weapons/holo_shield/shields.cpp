// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/holo_shield/shields.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace rac3::holo_shield {

namespace {
constexpr float kPi = 3.1415927f;
constexpr Vec kUp = {0.0f, 0.0f, 1.0f};
constexpr float kFurthest = 35.0f;      // units from the hero
constexpr float kLandingReach = 1.0f;
constexpr int kStands = 900, kBlinks = 660, kStruck = 30, kFolds = 20;  // ticks of 60 a second
constexpr float kRises = 0.032f, kWidens = 0.06f, kGrows = 0.04f;       // units a tick of 60

constexpr float kLinkReach = 6.0f, kHealReach = 5.0f;
constexpr int kLinkTicks = 3000, kDrainTicks = 180, kHealTicks = 45;
constexpr std::size_t kMostLinks = 12;

constexpr float kBoltReach = 7.5f, kPulseReach = 16.0f;
constexpr int kBoltAt = 15, kPulseEvery = 10, kClaimTicks = 35, kBoltTicks = 6;
constexpr std::uint32_t kBoltColour = 0x804020, kBoltHit = 0x410000, kHit = 0x10000;
constexpr int kPulseLeaves = 15, kPulseFades = 32, kPulseEnds = 38;
constexpr float kPulseGrows = 25.0f, kPulseFlies = 50.0f;  // units a second

bool same(Target a, Target b) { return a.slot == b.slot && a.identity == b.identity; }
}  // namespace

Vec Shield::rim(int point) const {
    const float a = static_cast<float>(point) * kPi / 6.0f;
    return at + y * (std::cos(a) * kRim * width) + z * (std::sin(a) * kRim * height);
}

void Shields::clear() {
    m_all.clear(), m_pulses.clear(), m_bolts.clear(), m_bursts.clear(), m_claims.clear();
}

void Shields::throw_one(Vec from, Vec velocity, const Master& master, const Balance& balance) {
    if (m_all.size() >= kMostShields) return;
    Shield s;
    s.id = m_next++;
    s.at = s.before = from, s.velocity = velocity;
    s.x = master.forward, s.y = master.side, s.z = master.up;
    s.hits = balance.hits;
    s.struck = m_pace.ticks(kStruck);
    s.drain = m_pace.ticks(kDrainTicks), s.heal = m_pace.ticks(kHealTicks);
    m_all.push_back(std::move(s));
}

void Shields::strike(std::uint32_t id) {
    for (Shield& s : m_all) {
        if (s.id == id && s.state == Shield::State::Stands) s.state = Shield::State::Struck;
    }
}

void Shields::step(std::size_t level, const Balance& balance, const Master& master, Field& field, const std::function<void(const Glint&)>& spark) {
    m_bursts.clear();
    for (Claim& c : m_claims) --c.left;
    m_claims.erase(std::remove_if(m_claims.begin(), m_claims.end(), [](const Claim& c) { return c.left <= 0; }), m_claims.end());

    std::vector<Shield> left;
    for (Shield& s : m_all) {
        bool stays = true;
        s.before = s.at;
        switch (s.state) {
        case Shield::State::Flies:
            stays = fly(s, balance, field);
            break;
        case Shield::State::Lands:
            field.noise(Noise::Unfold, s.at);
            s.state = Shield::State::Unfolds;
            break;
        case Shield::State::Unfolds:
            unfold(s);
            break;
        case Shield::State::Stands:
            if (++s.age > m_pace.ticks(kStands) || s.hits <= 0 || length(s.at - master.at) > kFurthest) s.state = Shield::State::Folds, s.age = 0;
            break;
        case Shield::State::Struck:
            if (++s.age > m_pace.ticks(kStands)) {
                s.state = Shield::State::Folds, s.age = 0;
                break;
            }
            answer(s, level, balance, field);
            break;
        case Shield::State::Folds:
            stays = ++s.age <= m_pace.ticks(kFolds);
            break;
        }
        if (!stays) continue;
        if (s.state == Shield::State::Stands && s.age > m_pace.ticks(kBlinks)) s.alarm = std::remainder(s.alarm + m_pace.a_tick(240.0f) * kPi / 180.0f, 2.0f * kPi);
        Vec now;
        if (s.ground && field.follow(s.ground, now)) {
            s.at = s.at + (now - s.ground_was), s.foot = s.foot + (now - s.ground_was);
            s.ground_was = now;
        }
        s.heals = false;
        for (Link& l : s.links) l.drawn = false;
        if (level > 0 && s.hits > 0 && s.state != Shield::State::Flies && master.health > 0 && master.health < master.most_health) drain(s, balance, master, field);
        left.push_back(std::move(s));
    }
    m_all = std::move(left);

    std::vector<Pulse> flying;
    for (Pulse& p : m_pulses) {
        if (go_on(p, balance, field)) flying.push_back(p);
    }
    m_pulses = std::move(flying);
    step_bolts(field, spark);
}

// Falls until it meets something. False once it has left the level.
bool Shields::fly(Shield& s, const Balance& balance, Field& field) {
    s.velocity.z -= m_pace.gravity(kShieldGravity);
    const Vec to = s.at + s.velocity;
    const auto inside = [](float v) { return v >= 2.0f && v <= 1021.0f; };
    if (!inside(to.x) || !inside(to.y) || !inside(to.z)) return false;
    ++s.age;
    Contact met;
    if (!field.meets(s.at, to, met)) {
        s.at = to;
        return true;
    }
    // It stays where it was just before.
    if (met.moby >= 0) {
        s.ground = field.ground(met.moby);
        if (s.ground && !field.follow(s.ground, s.ground_was)) s.ground = {};
    }
    s.foot = s.at - kUp * 0.25f;
    s.age = 0;
    s.state = Shield::State::Lands;
    field.hurt_around(met.point, kLandingReach, balance.landing, unit(s.velocity, kUp));
    return true;
}

void Shields::unfold(Shield& s) {
    const float faster = m_pace.pal ? 1.2f : 1.0f;
    if (s.width >= kFullWidth && s.height >= kFullHeight) {
        s.state = Shield::State::Stands;
        return;
    }
    if (s.height < kFullHeight) s.height += kGrows * faster;
    s.width += kWidens * faster;
    s.at = s.at + kUp * (kRises * faster);
}

// What it does while a hit shakes it.
void Shields::answer(Shield& s, std::size_t level, const Balance& balance, Field& field) {
    const int whole = m_pace.ticks(kStruck);
    if (s.struck == whole) {
        ++s.charge;
        s.hits = std::max(0, s.hits - 1);
        field.noise(Noise::Hit, s.at);
    }
    const auto near = [&](const Foe& f, float reach) { return length(f.centre - s.at) <= reach + f.radius; };
    if (level >= 4 && s.struck % m_pace.ticks(kPulseEvery) == 0) {
        for (const Foe& f : field.foes()) {
            if (!near(f, kPulseReach)) continue;
            if (std::any_of(m_claims.begin(), m_claims.end(), [&](const Claim& c) { return same(c.who, f.target); })) continue;
            m_claims.push_back({f.target, m_pace.ticks(kClaimTicks)});
            Pulse p;
            p.id = m_next++;
            p.tail = p.head = s.at, p.way = unit(f.aim - s.at);
            m_pulses.push_back(p);
            break;
        }
    } else if ((level == 2 || level == 3) && s.struck == m_pace.ticks(kBoltAt)) {
        for (const Foe& f : field.foes()) {
            if (!near(f, kBoltReach)) continue;
            Bolt b;
            b.target = f.target, b.damage = balance.damage[level];
            b.from = s.at, b.to = f.aim;
            b.colour = kBoltColour;
            b.life = bolt_shape(m_pace.pal).life, b.wait = m_pace.ticks(kBoltTicks);
            m_bolts.push_back(b);
            s.charge = 0;
            break;
        }
    }
    if (--s.struck <= 0) {
        field.noise(Noise::Unfold, s.at);
        s.state = Shield::State::Unfolds;
        s.struck = whole;
    }
}

void Shields::link(Shield& s, Link to, int ticks) {
    const bool known = std::any_of(s.links.begin(), s.links.end(), [&](const Link& l) { return l.hero == to.hero && same(l.to, to.to); });
    if (known || s.links.size() >= kMostLinks) return;
    to.left = ticks;
    for (std::size_t i = 0; i < 6; ++i) {
        to.angle[i] = m_random.between(-kPi, kPi);
        to.speed[i] = m_random.either_way(0.2f, 0.5f) * 0.5f;
        to.size[i] = m_random.between(3.25f, 4.75f) * 0.25f;
    }
    s.links.push_back(to);
}

// V2 on, while the hero is hurt: it takes health from an enemy, and gives it to him for its own hits.
void Shields::drain(Shield& s, const Balance& balance, const Master& master, Field& field) {
    for (const Foe& f : field.foes()) {
        if (length(f.centre - s.at) <= kLinkReach + f.radius) {
            Link foe;
            foe.to = f.target;
            link(s, foe, m_pace.ticks(kLinkTicks));
        }
    }
    Link him;
    him.hero = true;
    if (length(master.at - s.at) <= kLinkReach) link(s, him, m_pace.ticks(kLinkTicks));

    const Foe* drained = nullptr;
    for (Link& l : s.links) {
        for (std::size_t i = 0; i < 6; ++i) l.angle[i] = std::remainder(l.angle[i] + l.speed[i], 2.0f * kPi);
        --l.left;
        if (l.hero) {
            l.end = master.at + kUp * 0.8f;
            continue;
        }
        const auto foe = std::find_if(field.foes().begin(), field.foes().end(), [&](const Foe& f) { return same(f.target, l.to); });
        if (foe == field.foes().end()) {
            l.left = 0;
            continue;
        }
        l.end = foe->aim, l.drawn = true;
        if (--s.drain <= 0) {
            field.hurt(foe->target.slot, kHit, balance.drain, s.at, {});
            s.drain = m_pace.ticks(kDrainTicks);
        }
        drained = &*foe;
    }
    s.links.erase(std::remove_if(s.links.begin(), s.links.end(), [](const Link& l) { return l.left <= 0; }), s.links.end());
    if (drained == nullptr || length(master.at - s.at) >= kHealReach) return;
    for (Link& l : s.links) {
        if (!l.hero) continue;
        l.drawn = s.heals = true;
        if (--s.heal <= 0 && field.heal()) {
            s.heal = m_pace.ticks(kHealTicks);
            --s.hits;
        }
    }
}

// False once it is over.
bool Shields::go_on(Pulse& p, const Balance& balance, Field& field) {
    ++p.age;
    p.shown = false;
    p.strength = p.age > kPulseFades ? 1.0f - static_cast<float>(p.age - kPulseFades) / static_cast<float>(kPulseEnds - kPulseFades) : 1.0f;
    if (p.age >= kPulseEnds) return false;
    const Vec before = p.head;
    p.reach += m_pace.a_tick(kPulseGrows);
    p.head = p.tail + p.way * p.reach;
    p.shown = true;
    Contact met;
    if (field.meets(before, p.head, met)) {
        p.head = met.point;
        if (met.moby >= 0) field.hurt(met.moby, kHit, balance.damage.back() * balance.pulse * p.strength, before, p.way);
        m_bursts.push_back({met.point});
        return false;
    }
    if (p.age >= kPulseLeaves) p.tail = p.tail + p.way * m_pace.a_tick(kPulseFlies);
    return true;
}

// As the Rift Ripper's: the same routine of RAC3's.
void Shields::step_bolts(Field& field, const std::function<void(const Glint&)>& spark) {
    const BoltShape shape = bolt_shape(m_pace.pal);
    std::vector<Bolt> left;
    for (Bolt& b : m_bolts) {
        if (--b.life <= 0) continue;
        const auto foe = std::find_if(field.foes().begin(), field.foes().end(), [&](const Foe& f) { return same(f.target, b.target); });
        if (foe != field.foes().end()) {
            b.to = foe->aim;
        } else {
            b.target = {};
        }
        if (b.wait > 0 && --b.wait == 0 && b.target) field.hurt(b.target.slot, kBoltHit, b.damage, b.from, unit(b.to - b.from));
        reach_out(b, shape, m_pace.ticks(kBoltTicks), m_random);
        if (b.wait == 0) burst(b, m_random, spark);
        left.push_back(b);
    }
    m_bolts = std::move(left);
}

}  // namespace rac3::holo_shield
