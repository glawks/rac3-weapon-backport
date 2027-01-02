// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/flux_rifle/rifle.hpp"

#include <algorithm>
#include <utility>

namespace rac3::flux_rifle {

namespace {
constexpr float kLevelEdge = 2.0f, kLevelEnd = 1021.0f;  // where RAC3's shots leave the level

bool outside(Vec at) {
    const auto out = [](float x) { return !(x >= kLevelEdge && x <= kLevelEnd); };
    return out(at.x) || out(at.y) || out(at.z);
}

// Counts a tick off. True once there are none left.
bool over(int& ticks) { return ticks <= 0 || --ticks <= 0; }
}  // namespace

void Rifle::clear() {
    put_away();
    done();
    m_shots.clear();
    m_beams.clear();
    m_wounds.clear();
}

void Rifle::put_away() {
    m_out = m_pressed = false;
    m_state = State::Ready;
    m_wait = m_look = 0;
}

void Rifle::done() {
    m_flash.any = false;
    m_landings.clear();
}

void Rifle::tick(const Trigger& t, const Stance& stance, const Balance& balance, Field& field) {
    m_stance = stance;
    m_level = std::min(t.level, kLevels - 1);
    m_damage = balance.damage[m_level];
    m_pressed = false;
    if (!m_out) {
        m_out = true;
        m_state = State::Loads;
        m_wait = m_pace.ticks(22);  // .3667 of a second after he draws it
    }
    switch (m_state) {
    case State::Ready: {
        bool may = true;
        if (stance.scoped) {
            may = over(m_look);
        } else {
            m_look = m_pace.pal ? 33 : 40;
        }
        if (!t.may_fire || !t.pressed || !may) break;
        if (t.ammo > 0 && field.spend()) {
            m_pressed = true;
            m_state = State::Fires;
            m_wait = 2;
        } else {
            field.noise(Noise::Empty);
        }
        break;
    }
    case State::Fires:
        // At once through the scope.
        if (!over(m_wait) && !stance.scoped) break;
        field.noise(Noise::Shot);
        fire(field);
        m_state = State::Loads;
        m_wait = m_pace.ticks(60);
        break;
    case State::Loads:
        if (over(m_wait)) m_state = State::Ready;
        break;
    }
}

void Rifle::fire(Field& field) {
    const Stance& s = m_stance;
    m_flash = {true, s.scoped, m_level, s.muzzle};
    for (const Body& b : field.bodies()) {
        if ((b.enemy || b.breakable) && length(b.centre - s.muzzle) <= kMuzzleReach + b.radius) hurt({b, false, m_damage, s.muzzle, s.aim, false});
    }
    Shot shot;
    shot.id = m_next_id++;
    shot.level = m_level, shot.damage = m_damage, shot.scoped = s.scoped;
    shot.velocity = s.aim * m_pace.a_tick(kShotSpeed);
    shot.muzzle = shot.start = shot.at = s.muzzle;
    shot.left = m_pace.ticks(static_cast<int>(kShotReach / m_pace.a_tick(kShotSpeed)));
    shot.fade = shot.fades = m_pace.ticks(40);
    if (s.scoped) {
        shot.start = shot.at = s.muzzle + shot.velocity;
        shot.over = meets(shot, s.muzzle, field);
        Beam beam;
        beam.level = m_level, beam.damage = m_damage;
        // flux_scope_beam_spawn: it is seen from a little below the eye.
        beam.from = s.muzzle, beam.way = s.forward, beam.at = s.eye;
        beam.age = -1;  // its first tick is the next
        m_beams.push_back(beam);
    }
    m_shots.push_back(shot);
}

void Rifle::step(Field& field) {
    for (Shot& s : m_shots) {
        --s.fade;
        if (s.over) continue;
        const Vec before = s.at;
        s.at = s.at + s.velocity;
        ++s.age;
        s.over = outside(s.at) || meets(s, before, field) || over(s.left);
    }
    m_shots.erase(std::remove_if(m_shots.begin(), m_shots.end(), [](const Shot& s) { return s.over && s.fade <= 0; }), m_shots.end());

    for (Beam& b : m_beams) {
        if (b.age++ < 0 || b.spent) continue;
        const Vec before = b.at;
        b.at = b.at + b.way * kBeamSpeed;
        if (outside(b.at)) continue;
        Contact met;
        if (!field.shot(before, b.at, {}, met)) continue;
        strike(b, met, field);
        b.spent = true;
        // RAC3 looks six times in this tick, each time past the last one it met, and so finds two in turn: the first,
        // and what is behind it.
        Contact next;
        if (b.level < kPierces || met.moby < 0) continue;
        if (field.shot(met.point, b.at, {met.moby, field.identity(met.moby)}, next)) strike(b, next, field);
    }
    m_beams.erase(std::remove_if(m_beams.begin(), m_beams.end(), [&](const Beam& b) { return b.age >= beam_life(); }), m_beams.end());

    // The game keeps one hit a moby takes in a tick, so where the shot and the beam meet the same one in the same tick
    // the beam's waits for the next.
    std::vector<Wound> later;
    for (const Wound& w : m_wounds) {
        const bool twice = w.beam && std::any_of(m_wounds.begin(), m_wounds.end(), [&](const Wound& o) { return !o.beam && o.victim.slot == w.victim.slot; });
        if (twice) {
            later.push_back(w);
        } else {
            field.hurt(w.victim, w.blast, w.damage, w.from, w.push);
        }
    }
    m_wounds = std::move(later);
}

// flux_shot_hit. True when that ends it.
bool Rifle::meets(Shot& s, Vec before, Field& field) {
    Contact met;
    if (!field.shot(before, s.at, {}, met)) return false;
    m_landings.push_back({met.point - unit(s.velocity) * 0.25f, met.normal, s.level});
    if (met.moby < 0) return true;
    const std::vector<Body> all = field.bodies();
    const auto who = std::find_if(all.begin(), all.end(), [&](const Body& b) { return b.slot == met.moby; });
    hurt({who != all.end() ? *who : Body{met.moby, met.point, 0.0f}, false, s.damage, met.point, unit(s.velocity), false});
    return field.stops(met.moby);
}

// ball_damage where the beam hit: the one it hit, and whoever is in reach.
void Rifle::strike(const Beam& b, const Contact& met, Field& field) {
    const bool blast = b.level >= kExplodes;
    bool found = false;
    for (const Body& body : field.bodies()) {
        const bool hit = body.slot == met.moby;
        if (!hit && ((!body.enemy && !body.breakable) || length(body.centre - met.point) > beam_reach(b.level) + body.radius)) continue;
        found = found || hit;
        hurt({body, blast, b.damage, met.point, b.way, true});
    }
    if (!found && met.moby >= 0) hurt({{met.moby, met.point, 0.0f}, blast, b.damage, met.point, b.way, true});
}

// Of a shot and the ball at its muzzle only the stronger counts, and the same for all of a beam.
void Rifle::hurt(const Wound& wound) {
    const auto known = std::find_if(m_wounds.begin(), m_wounds.end(),
                                    [&](const Wound& w) { return w.beam == wound.beam && w.victim.slot == wound.victim.slot; });
    if (known == m_wounds.end()) {
        m_wounds.push_back(wound);
    } else if (wound.damage > known->damage) {
        *known = wound;
    }
}

}  // namespace rac3::flux_rifle
