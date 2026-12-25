// SPDX-License-Identifier: GPL-3.0-or-later
#include "shared/blast.hpp"

#include <cmath>

namespace rac3 {

namespace {
constexpr int kGlow = 0x35, kFlames = 0x5C;  // the kinds whose pictures it uses
constexpr float kPi = 3.1415927f, kEightyDegrees = 1.3962634f;
constexpr float kGravity = 0.0040555559f;
constexpr float kFlashSeen = 128.0f;         // units
// Its clock runs down from 60, and these come at 58, 57, 56, 55 and 54.
constexpr int kGlares = 2, kSmoke = 3, kDebris = 4, kSparkRing = 5, kGroundBurst = 6;
}  // namespace

Vec Blasts::sideways(Vec at, Vec eye, float speed, float spread) {
    const float angle = std::atan2(eye.y - at.y, eye.x - at.x) + m_random.either_way(0.0f, spread);
    return {std::cos(angle) * speed, std::sin(angle) * speed, 0.0f};
}

// RAC3 takes these from a table of 44 random numbers from -1 to 1.
Vec Blasts::scatter(float by) {
    return Vec{m_random.between(-1.0f, 1.0f), m_random.between(-1.0f, 1.0f), m_random.between(-1.0f, 1.0f)} * by;
}

Vec Blasts::any_way(float speed) {
    const float z = m_random.between(-1.0f, 1.0f), around = m_random.between(-kPi, kPi), flat = std::sqrt(1.0f - z * z);
    return Vec{std::cos(around) * flat, std::sin(around) * flat, z} * speed;
}

void Blasts::sparks(const Blast& b, Vec eye, int count, float size_min, float size_max, float size_end, std::uint32_t colour,
                    int kind, bool glow) {
    for (int i = 0; i < count; ++i) {
        Flame f;
        f.spin = static_cast<int>(m_random.either_way(2.0f, 5.0f));
        f.at = b.at + scatter(0.1f * b.scale);
        f.size = m_random.between(size_min, size_max) * b.scale;
        f.velocity = sideways(b.at, eye, m_random.between(9.0f, 12.0f) * b.scale, kEightyDegrees);
        f.velocity.z = m_random.between(0.0f, 12.0f) * b.scale;
        f.ticks = m_random.whole(30, 50);
        f.colour = colour;
        f.opacity = 0x7F;
        f.size_end = size_end * b.scale;
        f.gravity = kGravity;
        f.kind = kind;
        m_particles.add(f);
        if (!glow) continue;
        f.ticks = m_random.whole(30, 50);
        f.colour = b.colours.spark_glow;
        f.spin *= -2;
        f.opacity = 0x30;
        f.size *= 6.0f;
        f.size_end = 0.02f * b.scale;
        f.kind = 0;
        f.picture = {kGlow, 0};
        m_particles.add(f);
    }
}

// explosion_burst_spawn
void Blasts::add(const Blast& b, Vec eye) {
    const auto flame = [&](std::uint32_t colour, int opacity, int entry) {
        Fade f;
        f.at = b.at;
        f.ticks = 30;
        f.colour = colour;
        f.opacity = opacity;
        f.size = 3.0f * b.scale;
        f.size_end = 4.5f * b.scale;
        f.picture = {kFlames, entry};
        m_particles.add(f);
    };
    flame(b.colours.flame, 0x64, 0);
    flame(b.colours.flame2, 0x64, 0);
    for (const int entry : {5, 5, 6, 6}) flame(b.colours.flame, 0x7F, entry);
    sparks(b, eye, b.sparks, 0.6f, 1.0f, 0.01f, b.colours.spark, 1, true);
    sparks(b, eye, b.sparks2, 0.75f, 1.5f, 0.01f, b.colours.spark2, 5, false);
    sparks(b, eye, b.sparks3, 0.6f, 1.0f, 0.01f, b.colours.spark3, 3, false);
    if (b.dome) {
        const auto byte = [&](int shift) { return static_cast<int>(b.colours.dome >> shift & 0xFF); };
        Dome d;
        d.at = b.at;
        d.lift = {0.0f, 0.0f, 8.0f * b.scale};
        d.ticks = 16;
        d.red = byte(0), d.green = byte(8), d.blue = byte(16), d.opacity = byte(24);
        d.scale = 3.5f * b.scale;
        m_particles.add(d);
    }
    if (b.flash && length(b.at - eye) < kFlashSeen) m_flash = 3;  // tick() takes one off before it is seen
    m_all.push_back({b, 0});
}

// A hundred flames that run out in a circle across `normal`.
void Blasts::ring(const Blast& b, Vec at, Vec normal, Vec eye) {
    const Vec way = unit(cross(eye - b.at, normal), unit(cross(normal, {1.0f, 0.0f, 0.0f}), {0.0f, 1.0f, 0.0f}));
    float around = m_random.between(-kPi, kPi);
    for (int i = 0; i < 100; ++i) {
        Flame f;
        f.at = at;
        f.velocity = turned(way, normal, around) * (15.0f * b.scale);
        f.ticks = m_random.whole(20, 27);
        f.colour = b.colours.burst;
        f.spin = static_cast<int>(m_random.either_way(2.0f, 5.0f));
        f.opacity = 0x4F;
        f.opacity_end = 0;
        f.size = 1.1f * b.scale;
        f.size_end = 1.2f * b.scale;
        f.kind = 1;
        f.picture = {kFlames, 0};
        m_particles.add(f);
        around = std::remainder(around + 0.06346652f, 2.0f * kPi);
    }
}

// explosion_update
void Blasts::tick(Vec eye) {
    if (m_flash > 0) --m_flash;
    std::size_t kept = 0;
    for (std::size_t n = 0; n < m_all.size(); ++n) {
        Running r = m_all[n];
        const Blast& b = r.blast;
        ++r.age;
        if (r.age == kGlares) {
            for (int i = 0; i < b.glares; ++i) {
                m_particles.add(Glare{b.at, any_way(m_random.between(15.0f, 20.0f) * b.scale), m_random.whole(25, 40), kGravity});
            }
        } else if (r.age == kSmoke) {
            for (int i = 0; i < b.smoke; ++i) {
                Puff p;
                p.at = b.at + scatter(b.scale);
                const float speed = m_random.between(1.0f, 2.0f) * b.scale, rise = m_random.either_way(0.0f, kEightyDegrees);
                p.velocity = sideways(b.at, eye, speed * std::cos(rise), kPi / 2.0f);
                p.velocity.z = speed * std::sin(rise);
                p.ticks = m_random.whole(40, 70);
                p.colour = b.colours.smoke;
                p.opacity = 0x40;
                p.life = Puff::Life::ComesAndFades;
                p.come_ticks = m_random.whole(1, 10);
                p.spin = i % 2 == 0 ? -1 : 1;
                p.growth_max = 1.01f;
                p.size = 1.5f * b.scale;
                p.nearer = 4;
                m_particles.add(p);
            }
        } else if (r.age == kDebris) {
            for (int i = 0; i < b.debris; ++i) {
                const float rise = m_random.between(0.43633232f, 0.7853982f), around = m_random.between(-kPi, kPi);
                const Vec way = {std::cos(around) * std::cos(rise), std::sin(around) * std::cos(rise), std::sin(rise)};
                m_particles.add(Debris{b.at, way * (m_random.between(10.0f, 20.0f) * b.scale), m_random.whole(100, 125)});
            }
        } else if (r.age == kSparkRing && b.spark_ring) {
            ring(b, b.at, any_way(1.0f), eye);
        } else if (r.age == kGroundBurst && b.ground_burst) {
            const bool stands = length(b.normal) > 1e-6f;
            const Vec normal = stands ? unit(b.normal) : any_way(1.0f);
            ring(b, (stands ? b.surface : b.at) + normal * 0.05f, normal, eye);
        }
        if (r.age < kGroundBurst) m_all[kept++] = r;
    }
    m_all.resize(kept);
}

}  // namespace rac3
