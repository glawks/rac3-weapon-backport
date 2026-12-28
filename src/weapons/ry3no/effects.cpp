// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/ry3no/effects.hpp"

#include <cmath>
#include <cstdint>

namespace rac3::ry3no {

namespace {
// The kinds whose pictures it uses.
constexpr int kFlareGlow = 0x35, kSpark = 0x5B, kBlast = 0x5C;
constexpr Vec kUp = {0.0f, 0.0f, 1.0f};
constexpr float kEightyDegrees = 1.3962634f;

// `aim` leaned by `lean` radians: the start of a cone around it.
Vec leaned(Vec aim, float lean) { return turned(aim, unit(cross(kUp, aim), {0.0f, 1.0f, 0.0f}), lean); }
}  // namespace

void Effects::muzzle(std::size_t level, Vec from, Vec aim, Vec carried) {
    const Vec streaks = leaned(aim, 0.34906584f);
    float around = 0.0f;
    for (int i = 0; i < 10; ++i) {
        const Vec way = turned(streaks, aim, around);
        around += m_random.between(0.0f, 0.62831855f);
        m_particles.add(Streak{from, from + way * 0.75f, way * m_random.between(6.0f, 18.0f)});
    }
    const Vec sparks = leaned(aim, 12.0f * 0.017453292f);
    around = 0.0f;
    for (int i = 0; i < 10; ++i) {
        const Vec way = turned(sparks, aim, around);
        around += m_random.between(0.0f, 0.62831855f);
        Ember e;
        e.velocity = way * m_random.between(12.0f, 16.0f) + carried * 1.7f;
        // One tick back, so that its first tick has it here.
        e.at = from - e.velocity * (1.0f / 60.0f) + Vec{m_random.either_way(0.0f, 0.4f), m_random.either_way(0.0f, 0.4f),
                                                        m_random.either_way(0.0f, 0.4f)};
        e.ticks = 10;
        e.opacity = 0x6F;
        e.colour = 0x505070;
        e.spin = static_cast<int>(m_random.either_way(1.0f, 2.0f));
        e.size = m_random.between(0.4f, 0.75f);
        e.growth = 500.0f;
        e.drag = 0.95f;
        e.w = 0.0f;
        e.picture = {kSpark, level == 0 ? 1 : 0};
        m_particles.add(e);
    }
}

void Effects::smoke(std::size_t level, Vec before, Vec now, float step) {
    if (level == 1) return;
    const int count = static_cast<int>(step / 0.1f + 0.001f) / 4;
    if (count <= 0) return;
    const Vec apart = unit(now - before, {}) * (step / static_cast<float>(count));
    for (int i = 0; i < count; ++i) {
        Ember e;
        e.at = before + apart * static_cast<float>(i);
        e.velocity = kUp * -m_random.between(0.2f, 1.0f);
        const bool dark = m_random.coin();
        if (level == 0) {
            e.ticks = m_random.whole(30, 50);
            e.colour = dark ? 0x404040 : 0x7F7F7F;
        } else {
            e.ticks = m_random.whole(20, 40);
            e.colour = dark ? 0x204080 : 0x4080FF;
        }
        e.opacity = 0x50;
        e.spin = static_cast<int>(m_random.either_way(1.0f, 3.0f));
        e.size = 0.1f;
        e.growth = m_random.between(200.0f, 1000.0f);
        e.picture = {kBlast, 3};
        e.smoke = true;
        m_particles.add(e);
    }
}

void Effects::blast(std::size_t level, Vec at, Vec eye) {
    if (level == 0) {
        first_blast(at, eye);
    } else {
        later_blast(at, eye);
    }
}

// Level, up to 80 degrees off the way to the eye on either side.
Vec Effects::sideways(Vec at, Vec eye, float speed) {
    const float angle = std::atan2(eye.y - at.y, eye.x - at.x) + m_random.either_way(0.0f, kEightyDegrees);
    return {std::cos(angle) * speed, std::sin(angle) * speed, 0.0f};
}

// func_L01_003303B8 and func_L01_00331230, with the scale of 0.2 and the colours
// ryno_missile_update gives them.
void Effects::first_blast(Vec at, Vec eye) {
    constexpr float kScale = 0.2f;
    const auto fade = [&](std::uint32_t colour, int opacity, int entry) {
        Fade f;
        f.at = at;
        f.ticks = 30;
        f.colour = colour;
        f.opacity = opacity;
        f.size = kScale * 3.0f;
        f.size_end = kScale * 4.5f;
        f.picture = {kBlast, entry};
        m_particles.add(f);
    };
    fade(0xF78E38, 0x64, 0);
    fade(0xF76300, 0x64, 0);
    for (int i = 0; i < 2; ++i) fade(0xF78E38, 0x7F, 5);
    for (int i = 0; i < 2; ++i) fade(0xF78E38, 0x7F, 6);
    for (int i = 0; i < 7; ++i) {
        Flame f;
        // RAC3 takes the scatter from a table of 44 random numbers from -1 to 1.
        f.at = at + Vec{m_random.between(-1.0f, 1.0f), m_random.between(-1.0f, 1.0f), m_random.between(-1.0f, 1.0f)} *
                        (0.1f * kScale);
        f.velocity = sideways(at, eye, m_random.between(9.0f, 12.0f) * kScale);
        f.velocity.z = m_random.between(0.0f, 12.0f) * kScale;
        f.ticks = m_random.whole(30, 50);
        f.colour = 0xFF7F40;
        f.spin = static_cast<int>(m_random.either_way(2.0f, 5.0f));
        f.opacity = 0x7F;
        f.size = m_random.between(0.6f, 1.0f) * kScale;
        f.size_end = 0.01f * kScale;
        f.gravity = 0.0040556f;
        f.kind = 1;
        m_particles.add(f);
        // And its glow.
        f.ticks = m_random.whole(30, 50);
        f.colour = 0xFF2000;
        f.spin *= -2;
        f.opacity = 0x30;
        f.size *= 6.0f;
        f.size_end = 0.02f * kScale;
        f.kind = 0;
        f.picture = {kFlareGlow, 0};
        m_particles.add(f);
    }
    Dome d;
    d.at = at;
    d.lift = kUp * (8.0f * kScale);
    d.ticks = 16;
    d.blue = 0xFF;
    d.opacity = 0x28;
    d.scale = 3.5f * kScale;
    m_particles.add(d);
}

// func_L01_003DD9C8
void Effects::later_blast(Vec at, Vec eye) {
    for (int i = 0; i < 4; ++i) {
        Ember e;
        const float speed = m_random.between(0.5f, 1.0f), rise = m_random.between(0.0f, kEightyDegrees);
        e.velocity = sideways(at, eye, speed * std::cos(rise));
        e.velocity.z = speed * std::sin(rise);
        e.at = at + Vec{m_random.either_way(0.0f, 0.1f), m_random.either_way(0.0f, 0.1f), m_random.either_way(0.0f, 0.1f)};
        e.ticks = 30;
        e.opacity = 0x7F;
        e.colour = 0x20207F;
        e.spin = static_cast<int>(m_random.either_way(1.0f, 2.0f));
        e.size = m_random.between(0.05f, 0.2f);
        e.growth = 500.0f;
        m_particles.add(e);
    }
    using Angle = Flare::Angle;
    const auto flare = [&](int ticks, int opacity, std::uint32_t colour, Angle angle, int spin, int entry, float size,
                           float end) {
        Flare f;
        f.at = at;
        f.ticks = ticks;
        f.opacity = opacity;
        f.colour = colour;
        f.angle = angle;
        f.spin = spin;
        f.size = size;
        f.size_end = end;
        f.picture = {kBlast, entry};
        return f;
    };
    m_particles.add(flare(80, 0x64, 0xA0A0FF, Angle::Any, 4, 1, 0.1f, 1.05f));
    m_particles.add(flare(60, 0x3C, 0x0A32F7, Angle::Any, 0, 0, 0.4f, 2.05f));
    m_particles.add(flare(80, 0x32, 0x0A32F7, Angle::First, 2, 4, 0.15f, 1.65f));
    // These two stand still for 3 ticks first.
    for (const Flare& f : {flare(54, 0x3C, 0x0014F7, Angle::Any, 0, 0, 0.5f, 2.35f),
                           flare(54, 0x1E, 0x0014F7, Angle::Second, -2, 4, 0.3f, 1.75f)}) {
        Fade still;
        still.at = at;
        still.ticks = 3;
        still.colour = f.colour;
        still.opacity = still.opacity_end = f.opacity;
        still.size = still.size_end = f.size;
        still.picture = f.picture;
        m_particles.add(still);
        m_later.push_back({f, 3.0f / 60.0f});
    }
}

void Effects::tick(float seconds) {
    std::size_t kept = 0;
    for (Later& l : m_later) {
        l.wait -= seconds;
        if (l.wait > seconds * 0.5f) {
            m_later[kept++] = l;
        } else {
            m_particles.add(l.flare);
        }
    }
    m_later.resize(kept, Later{});
}

}  // namespace rac3::ry3no
