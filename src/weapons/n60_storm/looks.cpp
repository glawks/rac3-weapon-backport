// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/n60_storm/looks.hpp"

#include <algorithm>
#include <cmath>

namespace rac3::n60_storm {

namespace {
constexpr float kDegree = 0.017453292f;
constexpr float kInTheEye = 1.0f;  // units: what is on the gun is not seen in first person
constexpr float kParticle = 1.0f / 210000.0f;
}  // namespace

void Looks::clear() {
    clear_art();
    m_scroll = 0.0f;
}

void Looks::tick(const Storm& storm, std::uint32_t lamp, const Eye& eye, Particles& particles, Blasts& blasts) {
    begin(eye);
    if (storm.flash().any) muzzle(storm);
    for (const Bullet& b : storm.bullets()) {
        if (b.last()) {
            last_bullet(b, storm.times());
        } else {
            bullet(b);
        }
    }
    for (const Event& e : storm.events()) event(e, particles, blasts);
    const Stance& s = storm.stance();
    if (lamp != 0 && length(eye.at - s.gun) > kInTheEye) {
        const bool last = storm.last();
        const Vec place = last ? Vec{0.0f, -0.5f, 0.0f} : Vec{0.15f, -0.2f, 0.0f};
        sprite(s.gun + s.x * place.x + s.y * place.y + s.z * place.z, Art::Lamp, with_strength(lamp, 0x1A), (last ? 0.75f : 0.5f) * kMoteHalf, 0.15f,
               0.0f);
    }
    shock_arcs(storm.arcs(), m_random, Art::Band, Art::Star, particles);
    motes();
}

// ---- the muzzle ----

// n60_muzzle_draw with n60_muzzle_flames, and the N90's.
void Looks::muzzle(const Storm& storm) {
    const Stance& s = storm.stance();
    const Vec at = storm.flash().at;
    if (length(m_eye.at - at) < kInTheEye) return;
    const bool last = storm.last();
    if (last) {
        // n90_muzzle_flash_draw: from ahead of the muzzle back to it, as bright as six of them are.
        const Vec ahead = s.y * -1.0f, tip = at + ahead * 2.0f;
        const float half = m_random.between(0.75f, 0.95f), long_ = m_random.between(2.0f, 2.5f);
        for (int i = 0; i < 6; ++i) ribbon({tip, half, 0x7FFFFFFF, 0.0f}, {tip - ahead * long_, half, 0x7FFFFFFF, 1.0f}, Art::Streak, Quad::Blend::Add);
    }
    const float half = last ? 0.75f : 0.6f;
    for (int i = 0; i < 2; ++i) sprite(at, Art::Star, 0x3F204090, half, 0.0f, any_angle());
    sprite(at, Art::Halo, 0x3F204090, half, 0.08f, 0.0f);
    sprite(at, Art::Burst, 0x3F909090, last ? 0.94f : 0.75f, 0.0f, m_random.between(30.0f, 60.0f) * kDegree);

    for (int i = 0; i < 9; ++i) {
        Mote m;
        m.at = at - s.y * 0.1f + s.z * (0.15f - 0.0333f * static_cast<float>(i));
        m.life = ticks(4);
        m.art = Art::Fire, m.colour = 0x808080, m.opacity = 127.0f;
        m.size = m.size_end = 0.2f + m_random.either_way(0.0f, 0.15f);
        m.angle = any_angle();
        m_motes.push_back(m);
        m.art = Art::Glint, m.colour = 0x203080, m.opacity = 16.0f;
        m.size = m.size_end = 1.25f;
        m.angle = any_angle();
        m_motes.push_back(m);
    }
}

// ---- the bullets of V1 to V4 ----

void Looks::bullet(const Bullet& b) {
    const float roll = b.roll + static_cast<float>(b.age) * kDegree;
    for (const float turn : {-1.5f, 0.5f, 2.5f}) sprite(b.at, Art::Cross, 0x207F7F7F, 0.75f, 0.08f, roll * turn);
    for (const float turn : {0.5f, -0.5f}) sprite(b.at, Art::Star, 0x1000FFFF, 0.5f, 0.08f, roll * turn);
    sprite(b.at, Art::Core, 0x507F7F7F, 0.2f, 0.08f, any_angle());
    if (b.flown > 2.0f) {
        const Vec way = unit(b.velocity), back = b.at - way * 3.7f;
        const float half = m_random.between(0.45f, 0.7f), long_ = m_random.between(4.0f, 4.5f);
        ribbon({back, half, 0x7FFFFFFF, 0.0f}, {back + way * long_, half, 0x7FFFFFFF, 1.0f}, Art::Streak, Quad::Blend::Cover);
    }
    trail(b);
}

// n60_bullet_ember_trail.
void Looks::trail(const Bullet& b) {
    const float speed = length(b.velocity);
    const int pieces = std::clamp(static_cast<int>(speed / 0.1f), 1, 32);
    const Vec step = unit(b.at - b.before) * (speed / static_cast<float>(pieces));
    for (int i = 0; i < pieces; ++i) {
        const bool light = m_random.coin();
        Mote m;
        m.at = b.before + step * static_cast<float>(i);
        m.velocity = {0.0f, 0.0f, a_tick(m_random.between(0.1f, 0.3f))};
        m.art = m_random.coin() ? Art::Trail1 : Art::Trail2;
        m.colour = b.level == 0 ? 0x107F7F : b.level >= 2 ? 0x1010AF : light ? 0x407FFF : 0x4040FF;
        m.life = ticks(m_random.whole(3, 6));
        m.opacity = light ? 64.0f : 96.0f;
        m.smoke = !light;
        m.size = 0.2f, m.size_end = 0.2f + 1000.0f * kParticle * static_cast<float>(m.life);
        m.angle = any_angle(), m.spin = kSpin * m_random.either_way(1.0f, 3.0f);
        m_motes.push_back(m);
    }
    if (b.level == 0) return;
    Mote m;
    m.at = b.at;
    m.velocity = b.velocity * -0.0333333351f + off(0.1f) + Vec{0.0f, 0.0f, 0.05f};
    m.art = Art::Glint;
    m.colour = b.level >= 2 ? 0x1010AF : m_random.coin() ? 0x407FFF : 0x80DFFF;
    m.turns_to = true, m.colour_end = 0x0000FF;
    m.life = ticks(m_random.whole(10, 20));
    m.opacity = 127.0f;
    m.size = 0.45f;
    m.angle = any_angle();
    m.gravity = gravity(0.00166666671f), m.drag = 0.96f;
    m_motes.push_back(m);
}

// ---- V5's ----

void Looks::last_bullet(const Bullet& b, const Timing& times) {
    tail(b, times);
    if (b.over && b.left < times.fade) return;
    const float turn = any_angle();
    const auto light = [&](float angle, std::uint32_t colour, float opacity, float size) {
        Mote m;
        m.at = b.at, m.art = Art::Glint, m.colour = colour, m.life = 2;
        m.opacity = opacity, m.opacity_end = 16.0f;
        m.size = m.size_end = size, m.angle = angle;
        m_motes.push_back(m);
    };
    light(turn, 0x1020FF, 64.0f, 1.0f);
    light(turn + kPi, 0x1020FF, 64.0f, 1.0f);
    light(turn + kPi * 1.5f, 0x4F4FFF, 48.0f, 0.6f);
    for (int i = 0; i < 2; ++i) {
        Mote m;
        m.at = b.before + (b.at - b.before) * (0.4f * static_cast<float>(i)) + off(0.05f);
        m.art = Art::Fire, m.colour = 0x4080FF, m.life = ticks(15);
        m.opacity = 32.0f;
        m.size = m_random.between(0.2f, 0.6f), m.size_end = m.size * 0.2f;
        m.angle = any_angle();
        m_motes.push_back(m);
    }
}

// n90_bullet_tail_draw, where it was over the last ticks.
void Looks::tail(const Bullet& b, const Timing& times) {
    m_scroll = std::fmod(m_scroll + 0.9f, 1.0f);
    const float whole = b.over ? 64.0f * static_cast<float>(b.left) / static_cast<float>(times.fade) : 64.0f;
    const auto count = static_cast<float>(b.tail.size());
    const auto colour = [&](std::size_t i) {
        const float fade = 1.0f - static_cast<float>(i) / count;
        return i == 0 ? with_strength(0x707070, whole) : with_strength(between_colours(0x2020FF, 0x202020, fade), whole * fade);
    };
    for (std::size_t i = 1; i < b.tail.size(); ++i) {
        ribbon({b.tail[i - 1], 0.2f, colour(i - 1), m_scroll}, {b.tail[i], 0.2f, colour(i), m_scroll + 1.0f}, Art::Tail, Quad::Blend::Add);
    }
}

// ---- where they hit ----

void Looks::event(const Event& e, Particles& particles, Blasts& blasts) {
    Blast blast;
    blast.at = e.at, blast.surface = e.at, blast.normal = e.normal;
    blast.dome = true;
    switch (e.kind) {
    case Event::Kind::Blast:
        blast.sparks = 5, blast.sparks2 = blast.sparks3 = blast.smoke = 2;
        blast.scale = 0.14f;
        blast.ground_burst = true;
        blast.colours = {0x399EF7, 0x93F7, 0x409FFF, 0x90FF, 0x9FFF, 0x3094FF, 0x7F205F7F, 0x28005F7F, 0x30DFFF};
        blasts.add(blast, m_eye.at);
        break;
    case Event::Kind::Glance:
        embers(e.at, 8, particles);
        if (e.level >= 2) glares(e.at, 8, 0.05f, 0.1f, 0.03f, true, particles);
        if (e.level >= 3) bursts(e.at, false);
        break;
    case Event::Kind::Impact: {
        Vec at = e.at;
        if (e.bounces < 2) {
            blast.sparks = blast.sparks2 = blast.sparks3 = blast.smoke = blast.glares = 1;
            blast.scale = 0.17f;
            blast.colours = {0x2040FF, 0x63FF, 0x307FFF, 0x20FF, 0x8FFF, 0x2064FF, 0x7F3030FF, 0x280000FF, 0x1010FF};
            blasts.add(blast, m_eye.at);
            at = at + unit(m_eye.at - at) * 0.15f;
            const float down = m_random.between(-80.0f, -55.0f) * kDegree, around = any_angle(), fast = m_random.between(0.0f, 0.5f);
            Spark s;
            s.at = at + off(0.175f);
            s.velocity = Vec{std::cos(around) * std::cos(down), std::sin(around) * std::cos(down), std::sin(down)} * fast;
            s.ticks = e.small ? m_random.whole(10, 20) : m_random.whole(25, 60);
            s.colour = 0x4F5050FF, s.colour_end = 0x102434EE;
            s.size = m_random.between(50000.0f, 80000.0f) * kParticle;
            s.gravity = 0.00405555591f;
            s.trail = true;
            particles.add(s);
        }
        bursts(at, e.bounces < 2);
        glares(e.at, e.bounces < 2 ? 10 : 2, 0.1f, 0.2f, 0.05f, false, particles);
        break;
    }
    case Event::Kind::Fizzle:
        embers(e.at, e.bounces < 2 ? 5 : 2, particles);
        break;
    }
}

// Towards the eye, as all three weapons' that have them.
void Looks::embers(Vec at, int count, Particles& particles) {
    const Vec to_eye = m_eye.at - at;
    const float heading = std::atan2(to_eye.y, to_eye.x);
    for (int i = 0; i < count; ++i) {
        const float turn = heading + m_random.either_way(0.0f, 80.0f * kDegree), rise = m_random.between(0.0f, 80.0f * kDegree);
        Ember e;
        e.at = at + off(0.1f);
        e.velocity = Vec{std::cos(turn) * std::cos(rise), std::sin(turn) * std::cos(rise), std::sin(rise)} * m_random.between(0.5f, 1.0f);
        e.ticks = 30;
        e.opacity = 0x7F;
        e.colour = 0x7F7F7F;
        e.spin = m_random.coin() ? 1 : -1;
        e.size = m_random.between(0.05f, 0.2f);
        e.growth = 500.0f;
        particles.add(e);
    }
}

// Each goes a little further off the way than the last one. `slow` to `fast` is their speed and `scatter` how far off, in
// units a tick of 60 a second.
void Looks::glares(Vec at, int count, float slow, float fast, float scatter, bool rises, Particles& particles) {
    Vec way = unit(m_eye.at - at) * m_random.between(slow, fast);
    for (int i = 0; i < count; ++i) {
        const float x = m_random.between(-scatter, scatter), y = m_random.between(-scatter, scatter);
        way = way + Vec{x, y, rises ? 0.0f : m_random.between(-scatter, scatter)};
        if (rises) way.z = m_random.between(0.0f, scatter);
        particles.add(Glare{at, way * 60.0f, m_random.whole(25, 40), 0.00405555591f});
    }
}

// Five flashes, and three dark puffs with them.
void Looks::bursts(Vec at, bool smoke) {
    struct Burst {
        int life;
        float size_end, size;
        std::uint32_t colour;
        int angle, spin, delay;  // of 256, -1 for any
        Art art;
        bool smoke;
    };
    constexpr Burst kBursts[] = {
        {40, 0.1f, 1.05f, 0x64FFFFFF, -1, 4, 0, Art::Pop1, false},       {30, 0.4f, 2.05f, 0x3C3882F7, -1, 0, 0, Art::Pop0, false},
        {40, 0.15f, 1.65f, 0x323882F7, 0x40, 2, 0, Art::Pop4, false},    {27, 0.5f, 2.35f, 0x3C0045F7, -1, 0, 3, Art::Pop0, false},
        {27, 0.3f, 1.75f, 0x1E0045F7, 0x5A, -2, 3, Art::Pop4, false},    {10, 0.9f, 0.7f, 0x80141414, -1, 2, 0, Art::Pop2, true},
        {10, 1.7f, 0.7f, 0x80141414, -1, -1, 1, Art::Pop2, true},        {10, 2.0f, 1.5f, 0x64141414, -1, 1, 1, Art::Pop2, true},
    };
    const Vec to_eye = m_eye.at - at, place = at + unit(to_eye) * std::min(0.9f, length(to_eye) * 0.5f);
    for (const Burst& b : kBursts) {
        if (b.smoke && !smoke) continue;
        Mote m;
        m.at = place, m.art = b.art, m.colour = b.colour & 0xFFFFFF;
        m.life = ticks(b.life), m.delay = b.delay;
        m.opacity = static_cast<float>(b.colour >> 24);
        m.size = b.size, m.size_end = b.size_end;
        m.angle = b.angle < 0 ? any_angle() : static_cast<float>(b.angle) * kSpin;
        m.spin = static_cast<float>(b.spin) * kSpin;
        m.bursts = true, m.smoke = b.smoke;
        m_motes.push_back(m);
    }
}

}  // namespace rac3::n60_storm
