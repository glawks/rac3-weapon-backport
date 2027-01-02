// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/shock_blaster/blaster.hpp"

#include <algorithm>
#include <cmath>

namespace rac3::shock_blaster {

namespace {
constexpr float kPi = 3.1415927f;
constexpr int kBalls = 4;                            // around the barrel, V1's reach up close
constexpr float kBallPush = 1.75f, kRayPush = 1.5f;  // RAC2's own shotgun has 1.5 for both

// Counts down. True once it is at 0.
bool over(int& ticks) { return ticks <= 0 || --ticks == 0; }

bool same(Target a, Target b) { return a.slot == b.slot && a.identity == b.identity; }

// shock_blaster_ray: weaker with the distance.
float part_at(float distance) { return distance < 10.0f ? 1.0f : distance < 14.0f ? 0.75f : distance < 20.0f ? 0.5f : 0.125f; }
}  // namespace

void Blaster::clear() {
    put_away();
    done();
    m_arcs.clear();
    m_hurt.clear();
    m_hits.clear();
}

void Blaster::put_away() {
    m_state = State::Ready;
    m_charge = m_cooldown = m_delay = m_recover = m_pump = 0;
    m_charging = m_charged = m_fired = m_clicks = false;
    m_spokes = m_trail = m_glow = m_rings = m_beam = 0;
    m_wait = m_time.aim_wait;
}

void Blaster::done() {
    m_flash.any = false;
    m_rays.clear();
    m_fired = false;
    for (Arc& a : m_arcs) a.struck = false;
}

Vec Blaster::any_way(float length) {
    const float z = m_random.between(-1.0f, 1.0f), a = m_random.between(-kPi, kPi), flat = std::sqrt(std::max(0.0f, 1.0f - z * z));
    return Vec{flat * std::cos(a), flat * std::sin(a), z} * length;
}

// Whether a shot is asked for in this tick.
bool Blaster::pull(const Trigger& t, Field& field) {
    m_charging = false;
    if (t.level == 0) {
        m_charge = 0;
        return t.held;
    }
    if (t.held && t.ammo > 0 && t.may_fire) {
        const bool now = m_cannon ? m_charge == 0 : m_charge < kGrace;
        ++m_charge;
        m_charging = true;
        if (m_charge >= m_time.charge) m_charged = true;
        return now;
    }
    if (t.pressed && t.ammo <= 0) field.noise(Noise::Empty);
    const bool now = m_charge >= m_time.charge;
    m_charge = 0;
    return now;
}

void Blaster::fire(const Trigger& t, Field& field) {
    m_delay = t.raised ? m_time.pose_delay : kDelay;
    m_big = m_cannon || m_charged;
    m_was_charged = m_charged;
    for (int rounds = m_cannon && m_charged ? kBeamRounds : 1; rounds > 0 && field.spend(); --rounds) {
    }
    m_fired = m_clicks = true;
    m_state = State::Fires;
    m_spokes = kSpokeTicks, m_trail = m_time.flash, m_glow = m_time.glow;
    m_beam = m_cannon && m_charged ? m_time.beam : 0;
    m_rings = m_cannon != m_charged ? m_time.rings : 0;  // V5's without a charge, and the others' with one
}

void Blaster::tick(const Trigger& trigger, const Stance& stance, const Balance& balance, Field& field) {
    Trigger t = trigger;
    t.level = std::min(t.level, kLevels - 1);
    const bool cannon = t.level + 1 == kLevels;
    if (cannon != m_cannon) put_away();  // another gun
    m_cannon = cannon;
    m_stance = stance;
    m_fired = false;
    if (m_beam > 0 || m_state == State::Hits) m_bodies = field.bodies();

    if (m_pump > 0 && over(m_pump)) field.noise(Noise::Ready);
    if (m_state == State::Recovers && over(m_recover)) {
        if (m_cannon) field.noise(Noise::Ready);
        m_state = State::Ready;
    }
    if (m_cooldown > 0) --m_cooldown;
    bool steady = true;
    if (stance.first_person) {
        steady = over(m_wait);
    } else {
        m_wait = m_time.aim_wait;
    }

    // The looks of the last shot begin with its flash.
    if (m_delay == 0) {
        if (m_spokes > 0) --m_spokes;
        if (m_trail > 0) --m_trail;
        if (m_glow > 0) --m_glow;
    }

    if (pull(t, field) && t.may_fire && steady && m_state == State::Ready && m_cooldown == 0) {
        if (t.ammo > 0) {
            fire(t, field);
            if (m_beam > 0) m_bodies = field.bodies();
        } else if (t.pressed || m_clicks) {
            field.noise(Noise::Empty);
            m_clicks = false;
        }
    }

    const float damage = balance.damage[t.level];
    if (m_beam > 0) beam(damage * kBeamDamage);
    if (m_beam > 0) --m_beam;
    if (m_rings > 0) --m_rings;

    if ((m_state != State::Fires && m_state != State::Hits) || !over(m_delay)) return;
    if (m_state == State::Fires) {
        m_state = State::Hits;
        m_flash = {true, stance.muzzle, stance.aim, stance.gun};
        field.noise(m_cannon && m_charged ? Noise::Beam : Noise::Shot);
        return;
    }
    m_state = State::Recovers;
    m_recover = m_time.recover;
    if (!m_cannon) m_pump = m_time.pump;
    if (!m_cannon || !m_charged) strike(t.level, damage * (m_charged ? kChargedDamage : 1.0f), field);
    if (t.level == 0) m_cooldown = m_time.cooldown;
    m_charged = false;
}

// Everything around the barrel, then the pellets. Each goes through the enemies that those before it met.
void Blaster::strike(std::size_t level, float damage, Field& field) {
    const Stance& s = m_stance;
    std::vector<Target> shocked;
    const bool shocks = level >= 3;  // the shock mod comes with V4
    for (int ball = 0; ball < kBalls; ++ball) {
        const float n = static_cast<float>(ball + 1), reach = 1.5f + 0.25f * static_cast<float>(ball);
        const Vec at = s.gun + s.y * (-1.35f * n) + s.x * (-0.175f * n);
        for (const Body& b : m_bodies) {
            if ((!b.enemy && !b.breakable) || length(b.centre - at) > reach + b.radius) continue;
            hurt(b, damage, at, s.y * -kBallPush);
            if (shocks) shock(b, damage, shocked, field);
        }
    }
    const Vec side = unit(cross(s.up, s.aim), {0.0f, 1.0f, 0.0f});
    for (int i = m_cannon ? kCannonRays : kRays; i > 0; --i) {
        const float off = m_random.between(0.0f, 17.0f);
        const Vec way = turned(turned(s.aim, side, -off * kDegree), s.aim, m_random.between(-170.0f, 170.0f) * kDegree);
        shoot_ray(way, off, damage, shocks, shocked, field);
    }
    for (int i = -1; i <= 1; ++i) {
        const Vec way = turned(turned(s.aim, side, -15.0f * kDegree), s.aim, static_cast<float>(i) * 20.0f * kDegree);
        shoot_ray(way, 15.0f, damage, shocks, shocked, field);
    }
    field.solid();
}

void Blaster::shoot_ray(Vec way, float off, float damage, bool shocks, std::vector<Target>& shocked, Field& field) {
    const Vec from = m_stance.muzzle;
    Contact met;
    const bool any = field.shot(from, from + way * kReach, met);
    m_rays.push_back({from, any ? met.point : from + way * kReach, off});
    if (!any || met.moby < 0) return;
    const auto who = std::find_if(m_bodies.begin(), m_bodies.end(), [&](const Body& b) { return b.slot == met.moby; });
    if (who == m_bodies.end()) return;
    hurt(*who, damage * part_at(length(met.point - from)), met.point, way * kRayPush);
    if (shocks) shock(*who, damage, shocked, field);
    if (who->enemy) field.let_through(who->slot);
}

// Through walls and all, as RAC3's.
void Blaster::beam(float damage) {
    const Vec push = unit(any_way(1.0f)) * m_random.between(0.3f, 0.4f);
    for (int i = 1; i <= 20; ++i) {
        const Vec at = m_stance.muzzle + m_stance.aim * (2.0f * static_cast<float>(i));
        for (const Body& b : m_bodies) {
            if ((!b.enemy && !b.breakable) || length(b.centre - at) > 1.5f + b.radius) continue;
            hurt(b, damage, at, push);
        }
    }
}

// The strongest of a tick counts, as in both games.
void Blaster::hurt(const Body& victim, float damage, Vec from, Vec push) {
    const auto known = std::find_if(m_hits.begin(), m_hits.end(), [&](const Hit& h) { return h.victim.slot == victim.slot; });
    if (known == m_hits.end()) {
        m_hits.push_back({victim, damage, from, push});
    } else if (damage > known->damage) {
        *known = {victim, damage, from, push};
    }
}

// ---- the lightning ----

// weapon_shock_mod: RAC3 keeps an enemy shocked for no time at all here, so each strikes one other, once a shot.
void Blaster::shock(const Body& victim, float damage, std::vector<Target>& shocked, Field& field) {
    if (!victim.enemy) return;
    const Target who = {victim.slot, field.identity(victim.slot)};
    if (std::any_of(shocked.begin(), shocked.end(), [&](const Target& t) { return same(t, who); })) return;
    shocked.push_back(who);
    const std::vector<Candidate> all = field.enemies();
    const auto seen = std::find_if(all.begin(), all.end(), [&](const Candidate& c) { return same(c.target, who); });
    if (seen == all.end()) return;
    for (const Candidate& c : all) {
        if (same(c.target, who) || length(c.aim - victim.centre) > kShockReach + c.radius) continue;
        // Of the weapon's own damage, charged or not.
        add_arc(who, c.target, {}, {}, true, kShockTicks, kShockStays, (m_charged ? damage / kChargedDamage : damage) * kShockDamage, field);
        add_arc(who, c.target, {}, {}, false, kShockTicks, kShockStays, 0.0f, field);
        break;
    }
    if (m_random.whole(0, 10) != 0) return;
    const auto off = [&] { return any_way(victim.radius * m_random.between(0.3f, 0.65f)); };
    const Vec from = off(), to = off();
    add_arc(who, who, from, to, false, m_random.whole(5, 15), m_random.whole(15, 30), 0.0f, field);
}

void Blaster::add_arc(Target source, Target target, Vec from_off, Vec to_off, bool hurts, int reach, int stays, float damage, Field& field) {
    if (m_arcs.size() >= kMostArcs) return;
    Arc a;
    a.source = source, a.target = target;
    a.left = a.reach = reach, a.stays = stays;
    a.hurts = hurts, a.damage = damage;
    a.from_off = from_off, a.to_off = to_off;
    for (float& v : a.angle) v = m_random.between(-kPi, kPi);
    for (float& v : a.speed) v = m_random.either_way(0.001f, 0.005f);
    for (float& v : a.size) v = m_random.between(3.25f, 4.75f);
    if (!field.aim(source, a.from)) return;
    a.to = a.from = a.from + from_off;
    m_arcs.push_back(a);
}

void Blaster::step(Field& field) {
    for (Hurt& h : m_hurt) ++h.ticks;
    m_hurt.erase(std::remove_if(m_hurt.begin(), m_hurt.end(), [&](const Hurt& h) { return h.ticks > 60; }), m_hurt.end());

    for (Arc& a : m_arcs) {
        Vec at;
        if (field.aim(a.source, at)) a.from = at + a.from_off;
        const bool there = field.aim(a.target, at);
        // It turns fast until it is there.
        for (int i = 0; i < 6; ++i) a.angle[i] = std::remainder(a.angle[i] + a.speed[i] * (a.left > 0 ? 100.0f : 1.0f), 2.0f * kPi);
        const auto bend = [&](int i) {
            return Vec{std::cos(a.angle[i]) * a.size[i], std::sin(a.angle[i + 1]) * a.size[i + 1], -std::sin(a.angle[i + 2]) * a.size[i + 2]};
        };
        a.from_bend = bend(0), a.to_bend = bend(3);
        if (there) a.to = a.from + (at + a.to_off - a.from) * (1.0f - static_cast<float>(a.left) / static_cast<float>(a.reach));
        if (!over(a.left)) continue;
        --a.stays;
        if (!a.hurts) continue;
        a.hurts = false;
        if (!there) continue;
        const std::vector<Body> all = field.bodies();
        const auto who = std::find_if(all.begin(), all.end(), [&](const Body& b) { return b.slot == a.target.slot; });
        if (who == all.end()) continue;
        hurt(*who, a.damage, a.to, unit(a.to - a.from) * (1.0f / 30.0f));
        a.struck = true;
    }
    m_arcs.erase(std::remove_if(m_arcs.begin(), m_arcs.end(), [](const Arc& a) { return a.left <= 0 && a.stays <= 0; }), m_arcs.end());

    // moby_hit_damage: a hit does nothing when the last one by the same attacker is too short ago, and counts as the
    // last one then. So the beam hurts whoever stands in it once.
    for (const Hit& h : m_hits) {
        const Target who = {h.victim.slot, field.identity(h.victim.slot)};
        const auto known = std::find_if(m_hurt.begin(), m_hurt.end(), [&](const Hurt& k) { return same(k.who, who); });
        bool counts = true;
        if (known == m_hurt.end()) {
            m_hurt.push_back({who, 0});
        } else {
            counts = known->ticks >= m_time.forgets;
            known->ticks = 0;
        }
        if (counts) field.hurt(h.victim, h.damage, h.from, h.push);
    }
    m_hits.clear();
}

}  // namespace rac3::shock_blaster
