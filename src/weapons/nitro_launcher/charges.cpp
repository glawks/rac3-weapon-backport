// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/nitro_launcher/charges.hpp"

#include <algorithm>
#include <cmath>

namespace rac3::nitro_launcher {

namespace {
constexpr Vec kUp = {0.0f, 0.0f, 1.0f};
constexpr float kPi = 3.1415927f;
constexpr std::uint32_t kBlastHit = 0x1030000, kAcidHit = 0x110000, kFragmentHit = 0x10000;
constexpr float kStep = 1.0f / 60.0f;

float wrapped(float angle) { return std::remainder(angle, 2.0f * kPi); }

Vec way(float heading, float rise) {
    return {std::cos(heading) * std::cos(rise), std::sin(heading) * std::cos(rise), std::sin(rise)};
}

bool same(Target a, Target b) { return a.slot == b.slot && a.identity == b.identity; }

// True the first time `target` comes.
bool first(std::vector<Target>& all, Target target) {
    if (std::any_of(all.begin(), all.end(), [&](Target t) { return same(t, target); })) return false;
    all.push_back(target);
    return true;
}

// Its angles about its three axes, and then half of the way to standing upright.
void lay(Charge& c) {
    const auto turn = [&](Vec v) {
        return turned(turned(turned(v, {1, 0, 0}, c.roll), {0, 1, 0}, c.tilt), {0, 0, 1}, c.heading);
    };
    c.x = turn({1, 0, 0}), c.y = turn({0, 1, 0}), c.z = turn({0, 0, 1});
    const Vec axis = cross(c.z, kUp);
    if (length(axis) < 1e-4f) return;
    const float half = 0.5f * std::acos(std::clamp(dot(c.z, kUp), -1.0f, 1.0f));
    for (Vec* v : {&c.x, &c.y, &c.z}) *v = turned(*v, unit(axis), half);
}
}  // namespace

float Blast::reach() const {
    if (last()) return (1.0f - static_cast<float>(burns) / 30.0f) * 8.0f + 3.0f;
    return (1.0f - static_cast<float>(burns) / 20.0f) * (level == 3 ? 5.0f : 4.0f) + 2.0f;
}

void Charges::throw_one(std::size_t level, Vec from, Vec velocity) {
    Charge c;
    c.id = next_id();
    c.at = from, c.velocity = velocity;
    c.level = std::min(level, kLevels - 1);
    c.roll = any_angle(), c.tilt = any_angle(), c.heading = any_angle();
    lay(c);
    m_charges.push_back(c);
}

void Charges::clear() {
    m_charges.clear();
    m_blasts.clear();
    m_clouds.clear();
    m_fragments.clear();
}

void Charges::step(Vec hero, Field& field) {
    // What starts in this step moves from the next one on.
    const std::size_t blasts = m_blasts.size();
    std::vector<Charge> left;
    for (Charge& c : m_charges) {
        if (c.spent) {
            go_off(c, field);
        } else {
            move(c, field);
            left.push_back(c);
        }
    }
    m_charges = std::move(left);
    for (std::size_t i = 0; i < m_fragments.size();) {
        if (move(m_fragments[i], hero, field)) {
            ++i;
        } else {
            m_fragments.erase(m_fragments.begin() + static_cast<std::ptrdiff_t>(i));
        }
    }
    for (Cloud& c : m_clouds) move(c, field);
    m_clouds.erase(std::remove_if(m_clouds.begin(), m_clouds.end(), [](const Cloud& c) { return c.left <= 0; }), m_clouds.end());
    for (std::size_t i = 0; i < blasts; ++i) move(m_blasts[i], field);
    m_blasts.erase(std::remove_if(m_blasts.begin(), m_blasts.end(),
                                  [](const Blast& b) { return b.phase == Blast::Phase::Burns && b.burns <= 0; }),
                   m_blasts.end());
}

// ---- the charge ----

void Charges::move(Charge& c, Field& field) {
    if (c.fuse > 0) {
        // It goes on through whatever comes now, as RAC3's does.
        if (--c.fuse == 0) {
            c.spent = true;
            return;
        }
        c.at = c.at + c.velocity;
        c.velocity.z -= kGravity;
        return;
    }
    c.roll = wrapped(c.roll + 0.069813177f), c.tilt = wrapped(c.tilt + 0.189077333f);
    lay(c);
    const Vec before = c.at;
    c.at = c.at + c.velocity;
    c.velocity.z -= kGravity;
    Contact contact;
    if (field.shot(before, c.at, contact)) {
        if (contact.moby < 0 || field.breakable(contact.moby)) {
            c.fuse = 10;
            const Vec normal = unit(contact.normal, kUp);
            c.velocity = c.velocity - normal * (2.0f * dot(c.velocity, normal));
        } else {
            c.spent = true;
        }
    }
    const std::vector<Near> close = field.near(c.at, 1.5f);
    if (std::any_of(close.begin(), close.end(), [](const Near& n) { return n.enemy; })) c.spent = true;
    if (c.left > 0) --c.left;
    if (c.left < 10 && field.shot(c.at, c.at - kUp, contact)) c.spent = true;
}

void Charges::go_off(const Charge& c, Field& field) {
    Blast b;
    b.id = next_id();
    b.at = c.at, b.velocity = c.velocity;
    b.level = c.level;
    b.ground = c.at - kUp * 20.0f;
    Contact contact;
    if (field.shot(c.at, b.ground, contact)) b.ground = contact.point;
    if (b.last()) {
        b.left = 105, b.scale = 2.0f, b.burns = 30, b.ring_opacity = 80;
        b.intro = 20;
    } else {
        b.left = 100, b.scale = 1.5f, b.burns = 20, b.ring_opacity = 60;
    }
    m_blasts.push_back(b);
    field.went_off(b);
}

// ---- its blast ----

void Charges::move(Blast& b, Field& field) {
    const bool last = b.last();
    if (b.intro > 0 && --b.intro > 0) {
        const bool opens = b.intro >= 16;
        b.intro_high += opens ? 0.8f : -0.5f;
        b.intro_wide += opens ? 0.4f : -0.3f;
    }
    switch (b.phase) {
        case Blast::Phase::Gathers:
            --b.left;
            b.scale -= last ? 0.1f : 0.13f;
            if (b.left >= 91) {
                b.pull = std::min(b.pull + 0.1f, 1.0f);
                b.lens_turn = wrapped(b.lens_turn + 0.0465421155f);
                break;
            }
            b.phase = Blast::Phase::Flashes;
            if (last) break_out(b, field);
            break;
        case Blast::Phase::Flashes:
            --b.left;
            if (b.left >= (last ? 87 : 88)) {
                field.flashed(b);
                break;
            }
            b.phase = Blast::Phase::Burns;
            if (!last) break_out(b, field);
            break;
        case Blast::Phase::Burns:
            b.scale = std::min(b.scale + (last ? 0.5f : 0.4f), 1.6f);
            b.bands += 0.7f;
            if (--b.burns <= 0) break;
            b.ring += 0.8f;
            b.shrink = std::max(b.shrink - 0.0275f, 0.0f);
            b.ring_opacity = std::max(b.ring_opacity - 4, 0);
            field.burned(b);
            hurt_around(b, field);
            break;
    }
}

void Charges::hurt_around(Blast& b, Field& field) {
    for (const Near& n : field.near(b.at, b.reach())) {
        // RAC3 passes over a hit that comes again within eight ticks of the last, so a blast hurts each once.
        if (!first(b.hurt, n.target)) continue;
        field.hit(n.target.slot, kBlastHit, m_balance != nullptr ? m_balance->damage[b.level] : 0.0f, b.at, n.place - b.at);
    }
}

void Charges::break_out(Blast& b, Field& field) {
    field.burst(b);
    if (!b.last()) {
        if (b.level == 0) return;
        Cloud c;
        c.id = next_id();
        c.at = b.at, c.level = b.level;
        m_clouds.push_back(c);
        return;
    }
    const auto send = [&](Vec direction) {
        Fragment f;
        f.id = next_id();
        f.at = f.before = b.at;
        f.velocity = direction * (m_random.between(20.0f, 30.0f) * kStep);
        m_fragments.push_back(f);
    };
    int free = 10, looked = 0;
    for (const Near& n : field.near(b.at, 13.0f)) {
        if (++looked > 10) break;
        if (length(n.place - b.at) <= 8.0f) continue;
        send(unit(n.place - b.at));
        --free;
    }
    for (int i = 0; i < free + 5; ++i) send(way(any_angle(), m_random.between(-0.34906584f, 0.2617994f)));
}

// ---- the acid cloud ----

void Charges::move(Cloud& c, Field& field) {
    if (--c.left <= 0) return;
    const float radius = cloud_radius(c.level);
    if (c.level >= 2) {
        for (const Near& n : field.near(c.at, radius)) {
            if (!n.enemy) continue;
            field.struck(c, n.aim);
            if (!first(c.hurt, n.target)) continue;
            field.hit(n.target.slot, kAcidHit, m_balance != nullptr ? m_balance->damage[c.level] * kAcid : 0.0f, c.at, n.place - c.at);
        }
    }
    const float heading = any_angle();
    Vec to = c.at + way(heading, any_angle()) * radius;
    Contact contact;
    if (field.shot(c.at, to, contact)) to = contact.point;
    field.struck(c, to);
}

// ---- the Eruptor's small shots ----

bool Charges::move(Fragment& f, Vec hero, Field& field) {
    if (--f.left <= 0) return false;
    f.before = f.at;
    const Vec to = f.at + f.velocity;
    Contact contact;
    const bool hits = field.shot(f.at, to, contact);
    f.at = hits ? contact.point : to;
    f.flown += length(f.at - f.before);
    f.spin = wrapped(f.spin + kPi / 180.0f);
    field.flew(f);
    if (hits) {
        for (const Near& n : field.near(f.at, contact.moby >= 0 ? 1.0f : 0.6f)) {
            field.hit(n.target.slot, kFragmentHit, m_balance != nullptr ? m_balance->fragment : 0.0f, f.at, f.velocity);
        }
        field.burst(f);
        return false;
    }
    const auto inside = [](float v) { return v > 2.0f && v < 1021.0f; };
    return length(f.at - hero) < 80.0f && inside(f.at.x) && inside(f.at.y) && inside(f.at.z);
}

}  // namespace rac3::nitro_launcher
