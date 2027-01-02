// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/shock_blaster/blaster.hpp"

#include <algorithm>
#include <cmath>

namespace rac3::shock_blaster {

namespace {
constexpr int kBalls = 4;                            // around the barrel, V1's reach up close
constexpr float kBallPush = 1.75f, kRayPush = 1.5f;  // RAC2's own shotgun has 1.5 for both

// Counts down. True once it is at 0.
bool over(int& ticks) { return ticks <= 0 || --ticks == 0; }

// shock_blaster_ray: weaker with the distance.
float part_at(float distance) { return distance < 10.0f ? 1.0f : distance < 14.0f ? 0.75f : distance < 20.0f ? 0.5f : 0.125f; }
}  // namespace

void Blaster::clear() {
    put_away();
    done();
    m_arcs.clear();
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
    m_arcs.done();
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
            m_hits.add(b, damage, at, s.y * -kBallPush);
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
    m_hits.add(*who, damage * part_at(length(met.point - from)), met.point, way * kRayPush);
    if (shocks) shock(*who, damage, shocked, field);
    if (who->enemy) field.let_through(who->slot);
}

// Through walls and all, as RAC3's.
void Blaster::beam(float damage) {
    const Vec push = unit(any_way(m_random, 1.0f)) * m_random.between(0.3f, 0.4f);
    for (int i = 1; i <= 20; ++i) {
        const Vec at = m_stance.muzzle + m_stance.aim * (2.0f * static_cast<float>(i));
        for (const Body& b : m_bodies) {
            if ((!b.enemy && !b.breakable) || length(b.centre - at) > 1.5f + b.radius) continue;
            m_hits.add(b, damage, at, push);
        }
    }
}

// ---- the lightning ----

// Each strikes one other, once a shot.
void Blaster::shock(const Body& victim, float damage, std::vector<Target>& shocked, Field& field) {
    if (!victim.enemy) return;
    const Target who = {victim.slot, field.identity(victim.slot)};
    if (std::any_of(shocked.begin(), shocked.end(), [&](const Target& t) { return same(t, who); })) return;
    shocked.push_back(who);
    // Of the weapon's own damage, charged or not.
    m_arcs.strike(victim, who, (m_charged ? damage / kChargedDamage : damage) * kShockDamage, m_random, field);
}

void Blaster::step(Field& field) {
    m_hits.age();
    m_arcs.step(field, [&](const Body& victim, float damage, Vec from, Vec push) { m_hits.add(victim, damage, from, push); });
    // So the beam hurts whoever stands in it once.
    m_hits.post([&](int slot) { return field.identity(slot); },
                [&](const Body& victim, float damage, Vec from, Vec push) { field.hurt(victim, damage, from, push); });
}

}  // namespace rac3::shock_blaster
