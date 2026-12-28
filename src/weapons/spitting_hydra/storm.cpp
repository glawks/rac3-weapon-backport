// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/spitting_hydra/storm.hpp"

#include <algorithm>
#include <cmath>

namespace rac3::spitting_hydra {

namespace {
constexpr float kPi = 3.1415927f;
constexpr float kReach = 32.0f;         // units ahead, for an arc with no target
constexpr float kFurthest = 60.0f;      // from the gun: an arc that ends further off does not strike
constexpr int kStrikeAt = 27;           // what is left of the shot's ticks as it strikes
constexpr float kBow = 75.0f, kFarScale = 30.0f, kArcJitter = 0.2f;
constexpr float kBoltShare = 0.5f;      // of an arc's damage
constexpr int kBoltTicks = 5;           // from the start of a bolt to its hit, of 50 a second
constexpr std::size_t kMostBolts = 4;   // as many as RAC3 has lines for
constexpr int kFlying = 0x61;           // a kind of particle

bool is_last(std::size_t level) { return level + 1 >= kLevels; }
}  // namespace

Vec cubic(Vec start, Vec end, Vec bow, Vec far, float t) {
    const Vec a = (far - end) - (bow - start), b = (bow - start) - a, c = end - bow;
    return ((a * t + b) * t + c) * t + start;
}

void Storm::clear() {
    put_away();
    m_bolts.clear();
    m_hurt.clear();
}

void Storm::put_away() {
    let_go();
    m_timer = 0;
    m_fired = false;
    m_in_hand = false;
    m_glow = 0.0f;
}

// Back to where it was before the button went down.
void Storm::let_go() {
    m_charge = 0;
    m_charging = m_firing = m_full = false;
    m_targets.clear();
    m_marks.clear();
    m_arcs.clear();
    for (Feeler& f : m_feelers) f = {};
}

void Storm::tick(const Trigger& t, const Stance& stance, const Balance& balance, Field& field, Particles& particles) {
    m_stance = stance;
    m_in_hand = true;
    ++m_ticks;
    m_fired = m_charging = false;
    m_glow = 0.0f;
    m_marks.clear();
    const std::size_t level = std::min(t.level, kLevels - 1);
    m_last = is_last(level);

    if (t.ammo <= 0 && t.pressed && !m_firing && m_charge == 0) field.noise(Noise::Empty);
    if (t.held && t.ammo > 0 && !m_firing && t.may_fire) {
        hold(level, field);
        lay_charge(level, balance, field);
        return;
    }
    for (Feeler& f : m_feelers) f.shown = 0, f.touches = false;
    if (m_charge >= kReady) {
        if (!m_firing && !fire(level, field)) {
            let_go();
            return;
        }
        if (m_timer >= 5) m_glow = 0.7f;
        if (m_timer == kStrikeAt) strike(level, balance.damage[level], field, particles);
        if (m_ticks % 3 != 0 || m_since == 0) lay_arcs();
        ++m_since;
        if (--m_timer <= 0) {
            let_go();
        } else {
            show_arcs(level, balance.damage[level], field, particles);
        }
    } else if (m_charge > 0) {
        field.noise(Noise::Fizzle);
        let_go();
    }
}

void Storm::hold(std::size_t level, Field& field) {
    m_charging = true;
    m_charge = std::min(m_charge + 1, kFullCharge);
    m_timer = kFireTicks[level];
    m_glow = std::min(static_cast<float>(m_charge) * 0.007f, 0.7f);
    take(level, field);
    // The mark's colour changes for all of them once it has the last.
    for (std::size_t i = 0; i < m_targets.size(); ++i) {
        Vec at;
        if (!field.holds(m_targets[i], at)) continue;
        m_marks.push_back(at);
        if (i + 1 == kArcs[level]) m_full = true;
    }
}

// One more every so often, and at full charge one a tick.
void Storm::take(std::size_t level, Field& field) {
    if (m_charge % kTakeEvery[level] != 0 && m_charge != kFullCharge) return;
    if (m_targets.size() >= kArcs[level]) return;
    for (const Candidate& c : field.ahead(m_stance.muzzle, m_stance.aim)) {
        const auto same = [&](const Target& t) { return t.slot == c.target.slot && t.identity == c.target.identity; };
        Vec at;
        if (std::any_of(m_targets.begin(), m_targets.end(), same) || !field.holds(c.target, at)) continue;
        m_targets.push_back(c.target);
        field.noise(Noise::Take);
        return;
    }
}

// The arcs around the gun as it charges.
void Storm::lay_charge(std::size_t level, const Balance& balance, Field& field) {
    const Stance& s = m_stance;
    if (m_charge < 5) return;
    // Around the way he aims, and back from the muzzle.
    const auto bow = [&] { return s.muzzle + unit(turned(s.up, s.aim, m_random.between(-kPi, kPi))) * (m_random.between(1.0f, 4.0f) + m_glow); };
    if (m_ticks % 2 != 0 || m_charge == 5) {
        for (auto& points : m_charge_arcs) {
            const Vec to = bow(), far = s.muzzle + s.aim * (m_glow - m_random.between(1.0f, 4.0f));
            for (std::size_t i = 0; i < points.size(); ++i) {
                const float t = i + 1 == points.size() ? 1.0f : static_cast<float>(i) * 0.05f;
                points[i] = cubic(s.muzzle, s.body, to, far, t) + jitter(0.05f);
            }
        }
    }
    if (m_charge < kReady || level < 2) return;
    for (Feeler& f : m_feelers) {
        const Vec to = bow();
        f.touches = false;
        if (f.wait > 0) --f.wait;
        if (f.wait == 0) {
            const float z = m_random.between(-1.0f, 1.0f), a = m_random.between(-kPi, kPi), flat = std::sqrt(std::max(0.0f, 1.0f - z * z));
            const Vec reach = s.muzzle + Vec{flat * std::cos(a), flat * std::sin(a), z} * 3.0f;
            Contact met;
            if (field.shot(s.muzzle, reach, met)) {
                f.end = met.point;
            } else {
                f.end = s.hero + turned(s.aim, s.up, m_random.between(-70.0f, 70.0f) * kDegree) * 3.0f;
            }
            const int now = m_random.whole(15, 25);
            f.wait = m_pal ? (now * 5 + 2) / 6 : now;
        } else {
            const Vec far = s.muzzle + unit(f.end - s.muzzle) * (m_random.between(1.0f, 4.0f) + m_glow);
            for (std::size_t i = 0; i < f.points.size(); ++i) {
                const float t = i + 1 == f.points.size() ? 1.0f : static_cast<float>(i) * 0.1f;
                f.points[i] = cubic(s.muzzle, f.end, to, far, t) + jitter(0.04f);
            }
            f.laid = true;
        }
        if (!f.laid) continue;
        f.shown = f.points.size() - 1;
        for (std::size_t i = 1; i < f.points.size(); ++i) {
            if (!field.wall(f.points[i - 1], f.points[i], f.at)) continue;
            f.shown = i - 1, f.touches = true;
            if (is_last(level)) ball(f.at, 1.0f, balance.damage[level], field);
            break;
        }
    }
}

bool Storm::fire(std::size_t level, Field& field) {
    if (!field.spend()) return false;
    const Stance& s = m_stance;
    m_firing = m_fired = true;
    m_since = 0;
    m_timer = kFireTicks[level];
    field.noise(Noise::Shot);

    const bool small = level < 2, last = is_last(level), any = !m_targets.empty();
    float turn = small ? -107.0f : last ? -60.0f : -80.0f;
    const float step = small ? 107.0f : last ? 30.0f : 52.5f;
    const Vec sag = turned({0.0f, 0.0f, -kBow}, s.aim, turn * kDegree);
    const float share = last ? 0.35f : any ? m_random.between(0.05f, 0.1f) : 0.2f;
    Vec end = s.muzzle + s.aim * kReach;
    m_arcs.assign(kArcs[level], {});
    for (std::size_t i = 0; i < m_arcs.size(); ++i) {
        Arc& a = m_arcs[i];
        turn += step;
        a.bow = s.muzzle + turned(sag * share, s.aim, turn * kDegree);
        a.delay = static_cast<int>(i) * 2 + m_random.whole(0, 7);
        Vec at;
        if (i < m_targets.size() && field.holds(m_targets[i], at)) a.target = m_targets[i], end = at;
        // One without a target goes beside the last that has one.
        a.end = a.target ? end : end + jitter(0.2f);
    }
    send_bolt(level, field);
    return true;
}

// From the muzzle to who is near, or some way ahead.
void Storm::send_bolt(std::size_t level, Field& field) {
    const Stance& s = m_stance;
    if (m_bolts.size() >= kMostBolts) m_bolts.erase(m_bolts.begin());
    Bolt b;
    b.last = is_last(level);
    // RAC3 knows only the first gun's class there, so V5's starts at him.
    b.followed = !b.last;
    b.from = b.last ? s.hero + s.up * 0.75f : s.muzzle;
    b.to = s.hero + s.aim * 10.0f + s.up * 1.5f;
    Candidate found;
    if (!s.first_person && field.near(s.muzzle, s.aim, found)) {
        b.target = found.target;
    } else {
        Contact met;
        if (field.shot(b.from, b.to, met)) b.to = met.point + unit(b.from - met.point) * 0.2f;
    }
    b.colour = kBoltColour;
    b.life = bolt_shape(m_pal).life;
    b.wait = m_pal ? kBoltTicks : (kBoltTicks * 6 + 2) / 5;
    m_bolts.push_back(b);
}

void Storm::step(std::size_t level, Vec hero, Vec up, const Balance& balance, Field& field, Particles& particles) {
    const BoltShape shape = bolt_shape(m_pal);
    const int whole = m_pal ? kBoltTicks : (kBoltTicks * 6 + 2) / 5;
    std::size_t kept = 0;
    for (std::size_t i = 0; i < m_bolts.size(); ++i) {
        Bolt b = m_bolts[i];
        if (--b.life <= 0) continue;
        b.followed = b.followed && m_in_hand;
        b.from = b.followed ? m_stance.muzzle : hero + up * 0.75f;
        if (b.target && !field.aim(b.target, b.to)) b.target = {};
        if (b.wait > 0 && --b.wait == 0 && b.target) {
            const std::vector<Body> all = field.bodies();
            const auto who = std::find_if(all.begin(), all.end(), [&](const Body& v) { return v.slot == b.target.slot; });
            if (who != all.end()) {
                hurt(*who, b.last ? balance.last_bolt : kBoltShare * balance.damage[std::min(level, kLevels - 1)], b.from, unit(b.to - b.from), b.last, field);
            }
        }
        reach_out(b, shape, whole, m_random);
        if (b.wait == 0) burst(b, m_random, [&](const Glint& g) { particles.add(g); });
        m_bolts[kept++] = b;
    }
    m_bolts.resize(kept);

    // RAC3 forgets who hurt it last after two seconds.
    for (Hurt& h : m_hurt) ++h.ticks;
    m_hurt.erase(std::remove_if(m_hurt.begin(), m_hurt.end(), [](const Hurt& h) { return h.ticks > 100; }), m_hurt.end());
}

void Storm::lay_arcs() {
    const Vec from = m_stance.muzzle;
    for (Arc& a : m_arcs) {
        const Vec far = a.end + unit(a.end - from) * kFarScale;
        for (std::size_t i = 0; i < a.points.size(); ++i) {
            const float t = i + 1 == a.points.size() ? 1.0f : static_cast<float>(i) * 0.0625f;
            a.points[i] = cubic(from, a.end, a.bow, far, t) + jitter(kArcJitter);
        }
    }
}

// What of them is seen in this tick: up to the first wall, where they smoke and at V5 hurt too.
void Storm::show_arcs(std::size_t level, float damage, Field& field, Particles& particles) {
    for (Arc& a : m_arcs) {
        a.shown = 0;
        if (a.delay > 0 && --a.delay > 0) continue;
        a.shown = a.points.size() - 1;
        Vec at;
        for (std::size_t i = 1; i < a.points.size(); ++i) {
            if (!field.wall(a.points[i - 1], a.points[i], at)) continue;
            a.shown = i - 1;
            if (is_last(level)) ball(a.points[i - 1], 2.0f, damage, field);
            smoke(a.points[i - 1], a.points[i], 0x804020, particles);
            break;
        }
    }
}

void Storm::strike(std::size_t level, float damage, Field& field, Particles& particles) {
    const Vec from = m_stance.gun;
    for (const Arc& a : m_arcs) {
        if (length(a.end - from) >= kFurthest) continue;
        Contact met;
        const bool any = field.shot(from, a.end, met);
        // RAC3 strikes nothing then. Here a target counts, as its collision need not reach where one aims at it.
        if (!any && !a.target) continue;
        if (!any) met.point = a.end, met.moby = a.target.slot;
        const Vec way = unit(a.end - from);
        if (met.moby >= 0) {
            const std::vector<Body> all = field.bodies();
            const auto who = std::find_if(all.begin(), all.end(), [&](const Body& v) { return v.slot == met.moby; });
            if (who != all.end()) hurt(*who, damage, met.point, way, false, field);
        }
        ball(a.end, is_last(level) ? 2.0f : 1.0f, damage, field);
        for (int i = 0; i < 20; ++i) smoke(met.point, met.point, 0xFF8040, particles);
    }
}

// Everything within `reach`. RAC3 asks its collision for them. By their bounding spheres, only what can be hurt
// counts here.
void Storm::ball(Vec at, float reach, float damage, Field& field) {
    for (const Body& b : field.bodies()) {
        if ((!b.enemy && !b.breakable) || length(b.centre - at) > reach + b.radius) continue;
        hurt(b, damage, at, {0.0f, 0.0f, 1.0f}, false, field);
    }
}

// moby_hit_damage: a hit does nothing when the last one by the same attacker is too short ago, and counts as the
// last one then. Of several in one tick the game keeps the strongest by itself.
void Storm::hurt(const Body& victim, float damage, Vec from, Vec way, bool bolt, Field& field) {
    const Target who = {victim.slot, field.identity(victim.slot)};
    const auto known = std::find_if(m_hurt.begin(), m_hurt.end(), [&](const Hurt& h) {
        return h.who.slot == who.slot && h.who.identity == who.identity;
    });
    bool counts = true;
    if (known == m_hurt.end()) {
        m_hurt.push_back({who, 0, bolt, true});
    } else {
        // Each of V5's bolts is an attacker of its own.
        if (!bolt && !known->bolt) counts = known->ticks == 0 ? known->counts : known->ticks >= (m_pal ? 7 : 9);
        *known = {who, 0, bolt, counts};
    }
    if (counts) field.hurt(victim, damage, from, way);
}

// One puff and one spark. RAC3 throws the spark towards the eye.
void Storm::smoke(Vec around, Vec at, std::uint32_t colour, Particles& particles) {
    const auto off = [&](float most) {
        return Vec{m_random.either_way(0.0f, most), m_random.either_way(0.0f, most), m_random.either_way(0.0f, most)};
    };
    const int spin = static_cast<int>(m_random.either_way(1.0f, 2.0f));
    Puff p;
    p.at = around + off(0.2f);
    p.velocity = m_stance.up * m_random.between(0.2f, 3.0f);
    p.ticks = 90;
    p.colour = 0x7F202020;
    p.opacity = 0x30;
    p.life = Puff::Life::ComesAndFades;
    p.come_ticks = 5;
    p.spin = spin;
    p.growth_min = 1.0f, p.growth_max = 1.01f;
    p.size = m_random.between(0.3f, 0.75f);
    p.nearer = 4;
    p.smoke = true;
    particles.add(p);

    const Vec to_eye = m_stance.eye - at;
    const float heading = std::atan2(to_eye.y, to_eye.x) + m_random.either_way(0.0f, 80.0f * kDegree);
    const float rise = m_random.between(0.0f, 80.0f * kDegree), speed = m_random.between(1.0f, 2.0f);
    Ember e;
    e.at = around + off(0.1f);
    e.velocity = Vec{std::cos(heading) * std::cos(rise), std::sin(heading) * std::cos(rise), std::sin(rise)} * speed;
    e.ticks = 30;
    e.opacity = 0x7F;
    e.colour = colour;
    e.spin = spin;
    e.size = m_random.between(0.25f, 0.7f);
    e.growth = 500.0f;
    e.w = 0.0f;
    e.picture = {kFlying, 6, false};
    particles.add(e);
}

}  // namespace rac3::spitting_hydra
