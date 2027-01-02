// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/n60_storm/storm.hpp"

#include <algorithm>

namespace rac3::n60_storm {

namespace {
constexpr float kLevelEdge = 2.0f, kLevelEnd = 1021.0f;  // of the games' levels, all three ways
constexpr std::size_t kShocks = 3;                       // the shock mod comes with V4

// Counts down. True once it is at 0.
bool over(int& ticks) { return ticks <= 0 || --ticks == 0; }

// vec_reflect: one that already leaves the surface stays as it is.
Vec reflected(Vec v, Vec normal) {
    const Vec n = unit(normal, unit(v * -1.0f));
    const float into = dot(v, n);
    return into < 0.0f ? v - n * (2.0f * into) : v;
}

bool outside(Vec at) {
    const auto out = [](float x) { return !(x >= kLevelEdge && x <= kLevelEnd); };
    return out(at.x) || out(at.y) || out(at.z);
}
}  // namespace

void Storm::clear() {
    put_away();
    done();
    m_bullets.clear();
    m_arcs.clear();
    m_hits.clear(), m_arc_hits.clear();
}

void Storm::put_away() {
    m_wait = 0;
    m_firing = m_clicks = false;
}

void Storm::done() {
    m_flash.any = false;
    m_events.clear();
    m_arcs.done();
}

void Storm::tick(const Trigger& trigger, const Stance& stance, const Balance& balance, Field& field) {
    Trigger t = trigger;
    t.level = std::min(t.level, kLevels - 1);
    const bool last = t.level + 1 == kLevels;
    if (last != m_last) put_away();  // another gun
    m_last = last;
    m_stance = stance;
    m_firing = m_flash.any = false;
    if (!t.held || !t.may_fire) {
        // V1 to V4 fire at every press. V5's gun must come to rest from its last shot first, which takes as long as
        // its wait between two (n90_update asks for its movement).
        m_wait = m_last ? std::max(0, m_wait - 1) : 0;
        return;
    }
    m_firing = t.ammo > 0;
    if (!over(m_wait)) return;
    if (t.ammo > 0 && field.spend()) {
        fire(t, balance.damage[t.level]);
        field.noise(Noise::Shot);
        m_wait = m_last ? m_time.last_interval : m_time.interval;
        m_clicks = true;
    } else if (t.pressed || m_clicks) {
        field.noise(Noise::Empty);
        m_clicks = false;
    }
}

void Storm::fire(const Trigger& t, float damage) {
    const Stance& s = m_stance;
    const Vec from = s.muzzles[static_cast<std::size_t>(m_side)];
    m_flash = {true, m_side, from};
    Bullet b;
    b.id = m_next_id++;
    b.level = t.level, b.damage = damage;
    b.at = b.before = from;
    b.roll = m_random.between(-3.1415927f, 3.1415927f);
    const bool turned_to = s.target && !s.free_aim;
    if (m_last) {
        b.velocity = (turned_to ? unit(s.target_at - from, s.aim) : s.aim) * (kLastSpeed / m_time.second);
        b.target = s.target;
        b.left = static_cast<int>(30.0f / (kLastSpeed / m_time.second)) + 30;
        b.tail.push_back(from);
    } else {
        // Both of its barrels shoot the way from the first one.
        b.velocity = (turned_to ? unit(s.target_at - s.muzzles[0], s.aim) : s.aim) * (m_random.between(60.0f, 80.0f) / m_time.second);
    }
    m_side = 1 - m_side;
    m_bullets.push_back(std::move(b));
}

// ---- the bullets ----

void Storm::step(Field& field) {
    m_hits.age(), m_arc_hits.age();
    m_bodies.clear();
    if (!m_bullets.empty()) m_bodies = field.bodies();
    m_bullets.erase(std::remove_if(m_bullets.begin(), m_bullets.end(), [&](Bullet& b) { return b.last() ? fly_last(b, field) : fly(b, field); }),
                    m_bullets.end());
    m_arcs.step(field, [&](const Body& victim, float damage, Vec from, Vec push) { m_arc_hits.add(victim, damage, from, push); });
    const auto identity = [&](int slot) { return field.identity(slot); };
    const auto hurts = [&](const Body& victim, float damage, Vec from, Vec push) { field.hurt(victim, damage, from, push); };
    m_hits.post(identity, hurts);
    m_arc_hits.post(identity, hurts);
}

bool Storm::fly(Bullet& b, Field& field) {
    if (b.over) {
        if (b.level == 0) m_events.push_back({Event::Kind::Blast, b.at - unit(b.velocity) * 0.1f, b.tail.empty() ? Vec{} : b.tail.front(), b.level});
        return true;
    }
    b.before = b.at;
    b.at = b.at + b.velocity;
    b.flown += length(b.velocity);
    ++b.age;
    if (outside(b.at)) return true;
    Contact met;
    if (field.shot(b.before, b.at, met)) {
        const Vec push = b.velocity * 0.5f;
        const Body* const who = body(met.moby);
        if (b.level == 0) {
            b.at = met.point;
            b.over = true;
            b.tail = {met.normal};
            hurt(b, met, met.moby >= 0 ? 1.0f : 0.6f, push, field);
        } else if (who != nullptr && (who->enemy || who->breakable)) {
            b.over = true;
            shock(b, met, field);
            hurt(b, met, 1.0f, push, field);
        } else {
            // Off anything else, without hurting it.
            m_events.push_back({Event::Kind::Glance, met.point, met.normal, b.level});
            b.velocity = reflected(b.velocity, met.normal);
            b.at = met.point + b.velocity;
        }
    }
    if (b.age >= (b.level == 0 ? m_time.life : m_time.late_life)) {
        m_events.push_back({Event::Kind::Glance, b.at, {}, b.level});
        return true;
    }
    return false;
}

bool Storm::fly_last(Bullet& b, Field& field) {
    if (b.over) return over(b.left);
    b.before = b.at;
    if (b.target) {
        Vec aim;
        const float speed = length(b.velocity);
        if (field.follow(b.target, aim) && length(aim - b.at) > 0.0f) {
            b.velocity = unit(aim - b.at) * speed;
        } else {
            b.target = {};
        }
    }
    b.at = b.at + b.velocity;
    ++b.age;
    Contact met;
    if (field.shot(b.before, b.at, met)) {
        const Vec push = unit(b.velocity);
        const Body* const who = body(met.moby);
        const bool ends = met.moby >= 0 && ((who != nullptr && who->enemy) || field.identity(met.moby) >> 16 == kStopsAll);
        if (ends) {
            b.over = true;
            b.target = {};
            b.left = m_time.fade;
            shock(b, met, field);
        } else {
            // From where it is, past the surface, as RAC3's does. Met again on its way out, it goes on.
            ++b.bounces;
            b.velocity = reflected(b.velocity, met.normal);
        }
        if (met.moby >= 0) hurt(b, met, 1.0f, push, field);
        m_events.push_back({Event::Kind::Impact, met.point, met.normal, b.level, b.bounces, ends});
    } else if (over(b.left)) {
        m_events.push_back({Event::Kind::Fizzle, b.at, {}, b.level, b.bounces});
        b.over = true;
        b.target = {};
        b.left = m_time.fade;
    }
    b.tail.insert(b.tail.begin(), b.at);
    if (b.tail.size() > kTail) b.tail.resize(kTail);
    return outside(b.at) || b.bounces >= kMostBounces;
}

const Body* Storm::body(int slot) const {
    if (slot < 0) return nullptr;
    const auto found = std::find_if(m_bodies.begin(), m_bodies.end(), [&](const Body& b) { return b.slot == slot; });
    return found != m_bodies.end() ? &*found : nullptr;
}

// ball_damage: whoever is in reach of where it hit, and the one it hit at any rate.
void Storm::hurt(const Bullet& b, const Contact& met, float reach, Vec push, Field&) {
    for (const Body& body : m_bodies) {
        const bool hit = body.slot == met.moby;
        if (!hit && ((!body.enemy && !body.breakable) || length(body.centre - met.point) > reach + body.radius)) continue;
        m_hits.add(body, b.damage, met.point, push);
    }
}

void Storm::shock(const Bullet& b, const Contact& met, Field& field) {
    const Body* const who = body(met.moby);
    if (b.level < kShocks || who == nullptr || !who->enemy) return;
    m_arcs.strike(*who, {who->slot, field.identity(who->slot)}, b.damage * kShockDamage, m_random, field);
}

}  // namespace rac3::n60_storm
