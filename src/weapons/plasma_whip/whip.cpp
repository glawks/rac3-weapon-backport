// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/plasma_whip/whip.hpp"

#include <algorithm>

namespace rac3::plasma_whip {

namespace {
constexpr float kDegree = 0.017453292f;
constexpr int kAloneTicks = 26;  // about as long as the wrench's first swing
constexpr Vec kUp = {0.0f, 0.0f, 1.0f};

const Body* body_of(const std::vector<Body>& all, int slot) {
    const auto found = std::find_if(all.begin(), all.end(), [&](const Body& b) { return b.slot == slot; });
    return found != all.end() && (found->enemy || found->breakable) ? &*found : nullptr;
}
}  // namespace

void Whip::clear() {
    m_rope.put_away();
    m_flight.stop();
    m_shocks.clear(), m_cuts.clear();
    m_hits.clear(), m_shock_hits.clear(), m_cut_hits.clear();
    m_touches.clear(), m_eruptions.clear();
    m_toss = m_sent = false;
    m_alone = 0, m_last_state = m_last_timer = 0;
}

void Whip::step(const Now& now, const Balance& balance, Field& field) {
    m_touches.clear();
    if (now.held) m_level = now.level;
    const float damage = balance.damage[std::min(m_level, kLevels - 1)];
    if (now.held) {
        if (m_toss) m_flight.start(now.hand.at, m_toss_way);
        m_toss = false;
        if (m_flight.away()) m_flight.tick(now.hand.at, field);
        if (m_alone > 0 && ++m_alone > m_pace.ticks(kAloneTicks)) m_alone = 0;

        Rope::Motion motion;
        if (m_flight.away()) {
            motion.use = Rope::Use::Thrown;
        } else if (now.stance.state == kCombo) {
            motion = {Rope::Use::Swing, now.stance.timer, now.stance.swing == 2};
        } else if (now.stance.state == kSlam) {
            motion = {Rope::Use::Slam, now.stance.timer, false};
        } else if (m_alone > 0) {
            motion = {Rope::Use::Swing, m_alone, false};
        }
        m_rope.tick(m_flight.away() ? m_flight.grip() : now.hand, motion, [&](Vec above, float& height) { return field.floor(above, height); });
        if (m_rope.strikes()) strike(now, damage, field);
    } else {
        m_rope.put_away();
        m_flight.stop();
        m_toss = false, m_alone = 0;
    }
    waves(now, damage, field);

    const auto identity = [&](int slot) { return field.identity(slot); };
    const std::uint32_t kind = m_level < 2 ? kEarlyHit : kLateHit;
    m_hits.age(), m_shock_hits.age(), m_cut_hits.age();
    m_hits.post(identity, [&](const Body& b, float d, Vec from, Vec push) { field.hurt(b, d, from, push, kind); });
    m_shock_hits.post(identity, [&](const Body& b, float d, Vec from, Vec push) { field.hurt(b, d, from, push, kLateHit); });
    m_cut_hits.post(identity, [&](const Body& b, float d, Vec from, Vec push) { field.hurt(b, d, from, push, kLateHit); });
}

// Along each piece of the whip, and a longer one near its end.
void Whip::strike(const Now& now, float damage, Field& field) {
    const std::vector<Body> bodies = field.bodies();
    const Vec push = unit((m_flight.away() ? m_flight.grip() : now.hand).x) * 0.75f + kUp;
    const auto line = [&](Vec from, Vec to, bool seen) {
        Contact contact;
        if (!field.shot(from, to, contact)) return;
        const Body* const victim = body_of(bodies, contact.moby);
        if (victim != nullptr) m_hits.add(*victim, damage, contact.point, push);
        if (seen) m_touches.push_back({from, to, contact.point, unit(contact.normal, from - to), victim != nullptr && victim->enemy});
    };
    const auto& links = m_rope.links();
    for (std::size_t i = 0; i < kLinks; ++i) {
        const Vec from = m_rope.joint_before(i);
        if (i == 7) {
            const Vec start = links[6].joint;
            line(start, start + (links[7].point - start) * 1.5f, false);
        }
        line(from, links[i].point, true);
    }
}

void Whip::waves(const Now& now, float damage, Field& field) {
    const Stance& s = now.stance;
    // A strike after the other starts its time anew.
    if (s.state != m_last_state || s.timer < m_last_timer) m_sent = false;
    m_last_state = s.state, m_last_timer = s.timer;
    if (now.held && !m_sent && s.state == kSlam && now.level >= 3 && s.timer >= m_pace.ticks(20)) {
        m_sent = true;
        m_shocks.start(now.hand.at, now.forward, now.level + 1 == kLevels);
    }
    if (now.held && !m_sent && s.state == kCombo && now.level + 1 == kLevels && s.timer >= m_pace.ticks(s.swing == 2 ? 30 : 10)) {
        m_sent = true;
        const float aside = s.swing == 1 ? -20.0f : s.swing == 2 ? 10.0f : 0.0f;
        m_cuts.start(now.chest + now.forward, turned(now.forward, kUp, aside * kDegree));
    }

    m_eruptions = m_shocks.tick([&](Vec from, Vec to, Vec& at) { return field.ground(from, to, at); });
    m_cuts.tick();
    if (m_eruptions.empty() && m_cuts.all().empty()) return;
    const std::vector<Body> bodies = field.bodies();
    for (const Eruption& e : m_eruptions) {
        for (const Body& b : bodies) {
            if ((!b.enemy && !b.breakable) || length(b.centre - e.at) > kEruptionReach + b.radius) continue;
            m_shock_hits.add(b, damage * kEruptionPart, e.at, unit(b.centre - e.at, kUp) * 0.5f);
        }
    }
    for (const CuttingWave& w : m_cuts.all()) {
        // From one tip to the other: the first thing there. It flies on through walls.
        const auto points = w.points();
        Contact contact;
        if (!field.shot(points.front(), points.back(), contact)) continue;
        if (const Body* const victim = body_of(bodies, contact.moby)) m_cut_hits.add(*victim, damage, contact.point, w.step * 1.75f);
    }
}

}  // namespace rac3::plasma_whip
