// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/suck_cannon/shots.hpp"

#include <algorithm>

namespace rac3::suck_cannon {

namespace {
constexpr float kDegree = 0.017453292f;
constexpr float kFast = 40.0f;        // units a second
constexpr float kPull = 0.3f;         // units a tick towards its target, on both kinds of disc
constexpr int kLongest = 151;         // ticks on both, as is the comet's
constexpr int kCometLongest = 96;
constexpr float kLevelEdge = 2.0f, kLevelEnd = 1021.0f;  // of the games' levels, all three ways

// vec_reflect: one that already leaves the surface stays as it is.
Vec reflected(Vec v, Vec normal) {
    const float into = dot(v, normal);
    return into < 0.0f ? v - normal * (2.0f * into) : v;
}

bool outside(Vec at) {
    const auto out = [](float x) { return !(x >= kLevelEdge && x <= kLevelEnd); };
    return out(at.x) || out(at.y) || out(at.z);
}
}  // namespace

void Shots::shoot(int thing, std::size_t level, Vec muzzle, Vec along, Vec forward, Vec up, Target target) {
    Shot s;
    s.id = m_next++;
    s.thing = thing, s.level = level, s.comet = level >= 4;
    s.at = s.before = muzzle + along * 0.5f;
    s.velocity = along * m_pace.a_tick(kFast);
    s.x = unit(forward), s.y = unit(cross(up, s.x), {0.0f, 1.0f, 0.0f}), s.z = cross(s.x, s.y);
    s.target = target;
    s.trail.fill(s.at);
    m_all.push_back(s);
}

void Shots::end(const Shot& s, Vec at, Vec normal) {
    m_events.push_back({ShotEvent::Kind::Ends, at, normal, s.velocity, s.thing, s.level, s.comet, s.id});
}

void Shots::step(float damage, Field& field) {
    m_events.clear();
    std::vector<Shot> left;
    for (Shot& s : m_all) {
        s.before = s.at;
        if (s.comet ? comet_on(s, damage, field) : throw_on(s, damage, field)) left.push_back(s);
    }
    m_all = std::move(left);
}

bool Shots::throw_on(Shot& s, float damage, Field& field) {
    if (++s.age >= kLongest || outside(s.at)) {
        field.hurt(s.at, 0.6f, -1, damage, unit(s.velocity));
        end(s, s.at, {});
        return false;
    }
    s.size = std::min(s.size + 0.025f, 1.0f);
    // It turns about a point half a unit up from its foot.
    const Vec pivot = s.at + s.z * 0.5f;
    const auto turn = [&](Vec axis, float a_second) {
        const float angle = m_pace.a_tick(a_second * kDegree);
        s.x = turned(s.x, axis, angle), s.y = turned(s.y, axis, angle), s.z = turned(s.z, axis, angle);
    };
    turn(s.x, 500.0f), turn(s.y, 600.0f), turn(s.z, 720.0f);
    s.x = unit(s.x), s.y = unit(s.y - s.x * dot(s.x, s.y), {0.0f, 1.0f, 0.0f}), s.z = cross(s.x, s.y);
    s.at = pivot - s.z * 0.5f;

    Vec next = s.at + s.velocity, aim;
    if (s.target && field.follow(s.target, aim)) {
        next = next + unit(aim - next) * kPull;
    } else {
        s.target = {};
    }
    Contact met;
    if (field.meets(s.at, next, 0.2f, met)) {
        const Vec normal = unit(met.normal, unit(s.velocity * -1.0f));
        if (met.moby >= 0 || s.level == 0 || falls_apart(s.thing)) {
            field.hurt(met.point, 1.0f, met.moby, damage, unit(s.velocity));
            end(s, s.at, normal);
            return false;
        }
        m_events.push_back({ShotEvent::Kind::Ricochets, s.at, normal, s.velocity, s.thing, s.level, false, s.id});
        s.velocity = reflected(s.velocity, normal);
        // RAC3 puts it behind the wall for a tick. Here it stays in front.
        next = met.point + normal * 0.25f;
    }
    s.at = next;
    return true;
}

bool Shots::comet_on(Shot& s, float damage, Field& field) {
    const Vec from = s.at;
    s.at = s.at + s.velocity;
    Vec aim;
    if (s.target && field.follow(s.target, aim)) {
        s.at = s.at + unit(aim - s.at) * kPull;
    } else {
        s.target = {};
    }
    s.velocity.z -= 0.5f * (m_pace.pal ? 0.0004f : 0.000277777785f);
    for (std::size_t i = 2; i > 0; --i) s.trail[i] = s.trail[i] + (s.trail[i - 1] - s.trail[i]) * 0.2f;
    s.trail[0] = s.at;
    if (++s.age >= kCometLongest || outside(s.at)) return false;  // it just goes out
    Contact met;
    if (!field.meets(from, s.at, 0.05f, met)) return true;
    // Its blast hurts as much as it does.
    field.hurt(met.point, 3.0f, met.moby, damage, unit(s.velocity));
    end(s, met.point, unit(met.normal, unit(s.velocity * -1.0f)));
    return false;
}

}  // namespace rac3::suck_cannon
