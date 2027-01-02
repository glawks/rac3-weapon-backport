// SPDX-License-Identifier: GPL-3.0-or-later
#include "shared/shock.hpp"

#include <algorithm>
#include <cmath>

#include "shared/repeat_hits.hpp"

namespace rac3 {

namespace {
constexpr float kPi = 3.1415927f;
}

Vec any_way(Random& random, float length) {
    const float z = random.between(-1.0f, 1.0f), a = random.between(-kPi, kPi), flat = std::sqrt(std::max(0.0f, 1.0f - z * z));
    return Vec{flat * std::cos(a), flat * std::sin(a), z} * length;
}

void ShockArcs::strike(const Body& victim, Target who, float damage, Random& random, ShockField& field) {
    const std::vector<Candidate> all = field.enemies();
    const auto seen = std::find_if(all.begin(), all.end(), [&](const Candidate& c) { return same(c.target, who); });
    if (seen == all.end()) return;
    for (const Candidate& c : all) {
        if (same(c.target, who) || length(c.aim - victim.centre) > kShockReach + c.radius) continue;
        add(who, c.target, {}, {}, true, kShockTicks, kShockStays, damage, random, field);
        add(who, c.target, {}, {}, false, kShockTicks, kShockStays, 0.0f, random, field);
        break;
    }
    if (random.whole(0, 10) != 0) return;
    const auto off = [&] { return any_way(random, victim.radius * random.between(0.3f, 0.65f)); };
    const Vec from = off(), to = off();
    const int stays = random.whole(15, 30), reach = random.whole(5, 15);
    add(who, who, from, to, false, reach, stays, 0.0f, random, field);
}

void ShockArcs::add(Target source, Target target, Vec from_off, Vec to_off, bool hurts, int reach, int stays, float damage, Random& random,
                    ShockField& field) {
    if (m_arcs.size() >= kMostArcs) return;
    Arc a;
    a.source = source, a.target = target;
    a.left = a.reach = reach, a.stays = stays;
    a.hurts = hurts, a.damage = damage;
    a.from_off = from_off, a.to_off = to_off;
    for (float& v : a.angle) v = random.between(-kPi, kPi);
    for (float& v : a.speed) v = random.either_way(0.001f, 0.005f);
    for (float& v : a.size) v = random.between(3.25f, 4.75f);
    if (!field.aim(source, a.from)) return;
    a.to = a.from = a.from + from_off;
    m_arcs.push_back(a);
}

void ShockArcs::step(ShockField& field, const Hurt& hurt) {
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
        if (a.left > 0 && --a.left != 0) continue;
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
}

}  // namespace rac3
