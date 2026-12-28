// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/nitro_launcher/effects.hpp"

#include <cmath>
#include <cstdint>
#include <utility>

namespace rac3::nitro_launcher {

namespace {
// The kinds whose pictures it uses.
constexpr int kSmoke = 0x17, kSpark = 0x5B, kBlast = 0x5C, kFlying = 0x61;
constexpr Vec kUp = {0.0f, 0.0f, 1.0f};
constexpr float kPi = 3.1415927f, kEightyDegrees = 1.3962634f;
constexpr float kGravity = 0.00405555591f;
}  // namespace

void Effects::glint(Vec at, int ticks, float size, std::uint32_t colour, int opacity, int spin) {
    Glint g;
    g.at = at;
    g.ticks = ticks;
    g.size = size, g.size_end = 0.1f;
    g.colour = colour, g.opacity = opacity;
    g.spin = spin;
    g.any_angle = true;
    m_particles.add(g);
}

Flare Effects::flare(Vec at, int ticks, float size, float end, int opacity, int spin) const {
    Flare f;
    f.at = at;
    f.ticks = ticks;
    f.colour = 0x787878;
    f.opacity = opacity;
    f.spin = spin;
    f.size = size, f.size_end = end;
    f.picture = {kBlast, 2, false};
    return f;
}

void Effects::flashed(const Blast& b) {
    m_lit_next = true;
    const bool last = b.last();
    for (int i = 0; i < (last ? 100 : 50); ++i) {
        Flame f;
        f.at = last ? b.ground + kUp * 0.3f
                    : b.ground + Vec{m_random.either_way(0.0f, 0.15f), m_random.either_way(0.0f, 0.15f), 0.1f};
        const float way = m_random.between(-kPi, kPi), speed = last ? 15.0f : 10.0f;
        f.velocity = {std::cos(way) * speed, std::sin(way) * speed, 0.0f};
        f.ticks = m_random.whole(20, 40);
        f.colour = last ? 0x4080FF : b.level >= 2 ? 0x406080 : 0x606060;
        f.spin = -m_random.whole(2, 4);
        f.opacity = last ? 0x70 : 0x40, f.opacity_end = 0;
        f.size = last ? 0.8f : 0.6f, f.size_end = last ? 1.2f : 1.1f;
        f.picture = {kSmoke, 0};
        m_particles.add(f);
    }
}

void Effects::burst(const Blast& b, Vec eye) {
    if (!b.last()) {
        const bool later = b.level >= 2;
        glint(b.at, 20, 17.5f, later ? 0x204080 : 0x804020, 0xBF, 2);
        glint(b.at, 20, 12.5f, later ? 0x2040A0 : 0x604020, 0xBF, -2);
        glint(b.at, 20, 8.75f, 0xFFFFFF, 0xC0, 2);
        glint(b.at, 20, 6.25f, 0xFFFFFF, 0xB0, -2);
        m_particles.add(flare(b.at, 24, 2.7f, 2.1f, 0x46, 2));
        m_later.push_back({flare(b.at, 24, 5.1f, 2.1f, 0x46, -1)});
        m_later.push_back({flare(b.at, 24, 6.0f, 4.5f, 0x2D, 1)});
        return;
    }
    glint(b.at, 28, 21.0f, 0x204080, 0xBF, 1);
    glint(b.at, 28, 15.0f, 0x2040A0, 0xBF, -1);
    glint(b.at, 28, 10.5f, 0xFFFFFF, 0xC0, 1);
    glint(b.at, 28, 7.5f, 0xFFFFFF, 0xB0, -1);
    m_particles.add(flare(b.at, 40, 3.6f, 2.8f, 0x46, 2));
    m_later.push_back({flare(b.at, 40, 6.8f, 2.8f, 0x46, -1)});
    m_later.push_back({flare(b.at, 40, 8.0f, 6.0f, 0x2D, 1)});
    const float heading = std::atan2(eye.y - b.at.y, eye.x - b.at.x);
    for (int i = 0; i < 5; ++i) {
        const float rise = m_random.between(0.08726646f, 0.5235988f), around = heading + m_random.either_way(0.0f, kEightyDegrees);
        const Vec way = {std::cos(around) * std::cos(rise), std::sin(around) * std::cos(rise), std::sin(rise)};
        m_particles.add(Debris{b.at, way * m_random.between(8.0f, 15.0f), m_random.whole(100, 130)});
    }
    for (int i = 0; i < 5; ++i) {
        const auto off = [&] { return m_random.between(-0.2f, 0.2f); };
        Flame f;
        f.at = b.at + Vec{off(), off(), off()};
        const float around = heading + m_random.either_way(0.0f, kEightyDegrees), speed = m_random.between(7.0f, 10.0f);
        f.velocity = {std::cos(around) * speed, std::sin(around) * speed, m_random.between(0.0f, 12.0f)};
        f.ticks = m_random.whole(90, 150);
        f.colour = 0x273538;
        f.spin = static_cast<int>(m_random.either_way(2.0f, 6.0f));
        f.opacity = 0x7F;
        f.size = f.size_end = m_random.between(0.15f, 0.2f);
        f.gravity = kGravity;
        f.kind = 1;
        f.smoke = true;
        f.picture = {kFlying, m_random.whole(10, 12), false};
        m_particles.add(f);
    }
}

// The Eruptor's has none.
void Effects::burned(const Blast& b) {
    if (b.last()) return;
    for (int i = 0; i < 3; ++i) {
        const float rise = m_random.between(-1.39626336f, -0.95993108f), around = m_random.between(-kPi, kPi);
        const float speed = m_random.between(0.0f, 0.5f);
        const auto off = [&] { return m_random.either_way(0.0f, 0.3f); };
        Spark s;
        s.at = b.at + Vec{off(), off(), off()};
        s.velocity = Vec{std::cos(around) * std::cos(rise), std::sin(around) * std::cos(rise), std::sin(rise)} * speed;
        s.ticks = m_random.whole(15, 25);
        s.colour = b.level >= 2 ? 0x28204080 : 0x28323232;
        s.colour_end = 0x08101010;
        s.size = m_random.between(0.65f, 0.85f);
        s.gravity = 0.5f * 0.000277778f;
        s.trail = true;
        s.picture = {kSpark, b.level >= 2 ? 3 : 1, false};
        m_particles.add(s);
    }
}

void Effects::flew(const Fragment& f) {
    const Vec flown = f.at - f.before;
    const int count = static_cast<int>(length(flown) / 0.1f + 0.001f) - 2;
    for (int i = 0; i < count; ++i) {
        Ember e;
        e.at = f.before + flown * (static_cast<float>(i) / static_cast<float>(count));
        e.velocity = kUp * -m_random.between(0.1f, 0.2f);
        e.ticks = m_random.whole(3, 6);
        e.opacity = 0x60;
        e.colour = 0x4080FF;
        e.spin = static_cast<int>(m_random.either_way(1.0f, 3.0f));
        e.size = 0.3f;
        e.growth = 10000.0f;
        e.w = 0.0f;
        e.picture = {kSmoke, 0};
        m_particles.add(e);
    }
}

void Effects::burst(const Fragment& f, Vec eye) {
    rac3::Blast b;
    b.at = f.at;
    b.sparks = 5, b.sparks2 = 2, b.sparks3 = 2, b.smoke = 2, b.glares = 2;
    b.scale = 0.2f;
    m_blasts.add(b, eye);
}

void Effects::tick(Vec eye) {
    m_lit = std::exchange(m_lit_next, false);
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
    m_lit = m_lit_next = false;
}

}  // namespace rac3::nitro_launcher
