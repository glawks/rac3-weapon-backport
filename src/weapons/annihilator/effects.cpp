// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/annihilator/effects.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace rac3::annihilator {

namespace {
// The kinds whose pictures it uses.
constexpr int kSmoke = 0x17, kSpark = 0x5B, kBlast = 0x5C, kFlying = 0x61;
constexpr Vec kUp = {0.0f, 0.0f, 1.0f};
constexpr float kDegree = 0.017453292f, kEightyDegrees = 1.3962634f, kPi = 3.1415927f;
constexpr float kGravity = 0.0040555559f;

// `aim` leaned by `lean` radians: the start of a cone around it.
Vec leaned(Vec aim, float lean) { return turned(aim, unit(cross(kUp, aim), {0.0f, 1.0f, 0.0f}), lean); }
}  // namespace

Vec Effects::scatter(float by) {
    return {m_random.either_way(0.0f, by), m_random.either_way(0.0f, by), m_random.either_way(0.0f, by)};
}

void Effects::muzzle(Vec from, Vec aim, Vec carried) {
    m_smoke = 6;
    const Vec streaks = leaned(aim, 0.34906584f);
    float around = 0.0f;
    for (int i = 0; i < 20; ++i) {
        const Vec way = turned(streaks, aim, around);
        around += m_random.between(0.0f, 0.62831855f);
        m_particles.add(Streak{from, from + way * 0.75f, way * m_random.between(6.0f, 18.0f)});
    }
    // Their numbers are at D_L01_001DD910.
    const Vec sparks = leaned(aim, 12.0f * kDegree);
    around = 0.0f;
    for (int i = 0; i < 20; ++i) {
        const Vec way = turned(sparks, aim, around);
        around += m_random.between(0.0f, 0.62831855f);
        Ember e;
        e.velocity = way * m_random.between(12.0f, 16.0f) + carried * 1.7f;
        // One tick back, so that its first tick has it here.
        e.at = from - e.velocity * (1.0f / 60.0f) + scatter(0.4f);
        e.ticks = 10;
        e.opacity = 0x7F;
        e.colour = 0x404040;
        e.spin = static_cast<int>(m_random.either_way(1.0f, 2.0f));
        e.size = m_random.between(0.4f, 0.75f);
        e.growth = 500.0f;
        e.drag = 0.95f;
        e.w = 0.0f;
        e.picture = {kSpark, 0};
        m_particles.add(e);
    }
}

void Effects::muzzle_smoke(Vec gun, Vec side, Vec back) {
    if (m_smoke == 0) return;
    --m_smoke;
    Puff p;
    p.at = gun + back * 0.1f + side * 0.275f;
    p.velocity = back * (0.1f * 60.0f);
    p.nearer = 4;
    p.colour = 0x7F204080;
    p.ticks = 8;
    p.jitter = 0.04f;
    p.growth_min = 1.0f, p.growth_max = 0.9f;
    p.size = 0.4f;
    for (int i = 0; i < 4; ++i) {
        p.spin = m_random.whole(0, 15) * (m_random.coin() ? -1 : 1);
        m_particles.add(p);
    }
    p.colour = 0x7FFFFFFF;
    p.jitter = 0.02f;
    p.growth_max = 1.0f;
    p.spin = 16;
    p.size = 0.075f;
    p.ticks = 2;
    for (int i = 0; i < 3; ++i) {
        p.angle = m_random.whole(0, 254);
        m_particles.add(p);
        p.spin = -p.spin;
        p.ticks *= 2;
        p.size -= 0.015f;
    }
}

void Effects::flew(const Rocket& r) {
    const Vec flown = r.at - r.before;
    const float step = length(flown);
    const int count = static_cast<int>(step / 0.15f + 0.001f);
    for (int i = 0; i < count; ++i) {
        Ember e;
        e.at = r.before + flown * (static_cast<float>(i) / static_cast<float>(count));
        e.velocity = kUp * m_random.between(0.2f, 1.0f);
        e.ticks = m_random.whole(30, 55);
        e.spin = static_cast<int>(m_random.either_way(1.0f, 3.0f));
        e.size = 0.15f;
        e.growth = m_random.between(200.0f, 1000.0f);
        e.w = 0.0f;
        e.picture = {kSmoke, 0};
        if (m_random.coin()) {
            e.smoke = true;
            e.opacity = 64;
            e.growth *= 2.0f;
        } else {
            e.opacity = 80;
            e.colour = r.level == 0 ? 0x7F7F7F : 0x104080;
        }
        m_particles.add(e);
    }
}

void Effects::burst(const Rocket& r, const Contact& contact, Vec eye) {
    const bool last = r.level + 1 == kLevels;
    Blast b;
    b.at = last ? contact.point + unit(contact.normal, {}) : r.at;
    b.sparks = 0x19, b.sparks2 = 0x14, b.sparks3 = 0x14, b.smoke = 0x14;
    b.glares = r.level == 1 ? 0x23 : 0x2D;
    b.debris = last ? 1 : 2;
    b.scale = r.level == 0 ? 0.6f : last ? 1.5f : 1.0f;
    b.dome = b.flash = b.ground_burst = true;
    b.surface = contact.point, b.normal = contact.normal;
    m_blasts.add(b, eye);
    if (r.level == 0) return;
    if (!last) {
        const Vec at = r.at + unit(eye - r.at) * 0.5f;
        const struct { float size; std::uint32_t colour; int opacity, spin; } sparkles[] = {
            {10.5f, 0xFF4020, 0xBF, 1}, {7.5f, 0xFF8040, 0xBF, -1}, {5.25f, 0xFF8080, 0xC0, 1}, {3.75f, 0xFF8080, 0xB0, -1}};
        for (const auto& s : sparkles) {
            Glint g;
            g.at = at;
            g.ticks = 0x1C;
            g.size = s.size, g.size_end = 0.1f;
            g.colour = s.colour, g.opacity = s.opacity;
            g.spin = s.spin;
            g.any_angle = true;
            m_particles.add(g);
        }
        const auto flare = [&](float size, float end, int opacity, int spin) {
            Flare f;
            f.at = at;
            f.ticks = 0x28;
            f.colour = 0x787878;
            f.opacity = opacity;
            f.spin = spin;
            f.size = size, f.size_end = end;
            f.picture = {kBlast, 2, false};
            return f;
        };
        m_particles.add(flare(3.6f, 1.4f, 0x46, 2));
        m_later.push_back({flare(6.8f, 1.4f, 0x46, -1)});
        m_later.push_back({flare(8.0f, 3.0f, 0x2D, 1)});
        return;
    }
    for (int i = 0; i < 2; ++i) {
        const float rise = m_random.between(0.08726646f, 0.5235988f), around = m_random.between(-kPi, kPi);
        const Vec way = {std::cos(around) * std::cos(rise), std::sin(around) * std::cos(rise), std::sin(rise)};
        m_particles.add(Debris{r.at, way * m_random.between(8.0f, 15.0f), m_random.whole(100, 130)});
    }
    const float heading = std::atan2(eye.y - r.at.y, eye.x - r.at.x);
    for (int i = 0; i < 15; ++i) {
        Flame f;
        f.at = r.at + scatter(0.2f);
        const float way = heading + m_random.either_way(0.0f, kEightyDegrees), speed = m_random.between(7.0f, 10.0f);
        f.velocity = {std::cos(way) * speed, std::sin(way) * speed, m_random.between(0.0f, 12.0f)};
        f.ticks = m_random.whole(90, 150);
        f.colour = 0x273538;
        f.spin = static_cast<int>(m_random.either_way(2.0f, 6.0f));
        f.opacity = 0x7F;
        f.size = f.size_end = m_random.between(0.175f, 0.35f);
        f.gravity = kGravity;
        f.kind = 1;
        f.smoke = true;
        f.picture = {kFlying, m_random.whole(10, 12), false};
        m_particles.add(f);
    }
}

void Effects::burst(const Mine& m, Vec eye) {
    Blast b;
    b.at = m.at;
    b.sparks = 6, b.sparks2 = 5, b.sparks3 = 6, b.smoke = 8, b.glares = 10;
    b.scale = m.heavy ? 1.0f : 0.6f;
    m_blasts.add(b, eye);
}

void Effects::flew(const Seeker& s, float travelled, bool near) {
    if (!near) return;
    m_particles.add(Rising{s.tail(), 50, 100, travelled * 0.5f, static_cast<int>(s.age) % 2 != 0});
}

void Effects::burst(const Seeker& s, Vec eye) {
    Blast b;
    b.at = s.at;
    b.sparks = b.sparks2 = b.sparks3 = b.smoke = b.glares = 1;
    b.scale = 0.4f;
    b.dome = true;
    m_blasts.add(b, eye);
}

void Effects::tick(Vec eye) {
    std::vector<Later> left;
    for (Later& l : m_later) {
        if (l.due) {
            m_particles.add(l.flare);
        } else {
            left.push_back({l.flare, true});
        }
    }
    m_later = std::move(left);
    m_blasts.tick(eye);
}

void Effects::clear() {
    m_blasts.clear();
    m_later.clear();
    m_smoke = 0;
}

}  // namespace rac3::annihilator
