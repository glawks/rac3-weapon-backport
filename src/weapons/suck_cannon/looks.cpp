// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/suck_cannon/looks.hpp"

#include <algorithm>
#include <cmath>

namespace rac3::suck_cannon {

namespace {
constexpr float kDegree = 0.017453292f;
constexpr Vec kUp = {0.0f, 0.0f, 1.0f};
constexpr int kFull = 0x20;
}  // namespace

void Looks::clear() {
    clear_art();
    m_afterglows.clear();
}

void Looks::start(const Eye& eye) {
    begin(eye);
    for (Afterglow& a : m_afterglows) --a.left;
    m_afterglows.erase(std::remove_if(m_afterglows.begin(), m_afterglows.end(), [](const Afterglow& a) { return a.left <= 0; }), m_afterglows.end());
}

Vec Looks::jitter(float by) {
    const float x = m_random.between(-by, by), y = m_random.between(-by, by), z = m_random.between(-by, by);
    return {x, y, z};
}

void Looks::sprite_mote(Vec at, Vec velocity, const Sprite& s) {
    Mote m;
    m.at = at, m.velocity = velocity;
    m.art = s.art, m.colour = s.colour;
    m.life = std::max(1, s.life);
    m.opacity = s.opacity, m.opacity_end = s.opacity_end;
    m.size = s.size, m.size_end = s.size_end;
    m.angle = any_angle(), m.spin = s.spin * kSpin;
    m.gravity = s.gravity;
    m.smoke = s.covers;
    m_motes.push_back(m);
}

// ---- the vortex ----

void Looks::vortex(const Vortex& vortex, std::size_t level) {
    if (!vortex.seen()) return;
    const auto& points = vortex.points();
    const auto& centres = vortex.centres();
    const auto& strength = vortex.strength();
    const std::uint32_t colour = level >= 2 ? 0x406080 : 0x404040;
    constexpr float kU = 0.3f, kV = 0.05f;
    const auto of_ring = [&](std::size_t ring) {
        if (ring == 0) return with_strength(0x404040u, kFull);
        if (ring + 1 == kRings) return 0x404040u;
        return with_strength(colour, std::clamp(strength[ring], 0, kFull));
    };
    float u = m_scroll_u;
    for (std::size_t ring = 1; ring < kRings; ++ring, u += kU) {
        float v = m_scroll_v;
        m_scroll_v = std::fmod(m_scroll_v + 0.006f, 7.0f);
        if (strength[ring] <= 0 && strength[ring - 1] <= 0) continue;
        const std::uint32_t far = of_ring(ring), near = ring == 1 && strength[0] <= 0 ? 0x404040u : of_ring(ring - 1);
        for (std::size_t k = 0; k < kRingPoints; ++k, v += kV) {
            const std::size_t next = (k + 1) % kRingPoints;
            const Vec a = points[ring][k], b = points[ring][next], c = points[ring - 1][k], d = points[ring - 1][next];
            // The half of it that faces the eye.
            const Vec out = (a + b + c + d) * 0.25f - (centres[ring] + centres[ring - 1]) * 0.5f;
            if (dot(out, m_eye.at - a) < 0.0f) continue;
            Quad q;
            q.picture = static_cast<int>(Art::Tube), q.hides = false;
            q.corners = {{{a, far, {u + kU, v}}, {b, far, {u + kU, v + kV}}, {c, near, {u, v}}, {d, near, {u, v + kV}}}};
            add(q);
        }
    }
    m_scroll_u = std::fmod(m_scroll_u + 0.001f, 7.0f);
    arcs(vortex);

    for (const Rider& r : vortex.riders()) {
        const Art art = !r.rubble ? Art::Smoke : static_cast<Art>(static_cast<int>(Art::Chip) + r.picture);
        const Vec right = unit(cross(m_eye.forward, m_eye.up), {0.0f, 1.0f, 0.0f});
        const std::uint32_t c = with_strength(r.colour, r.strength * static_cast<float>(r.left) / 200.0f);
        const Vec side = turned(right, m_eye.forward, r.angle) * (r.size * kMoteHalf), up = cross(side, m_eye.forward);
        Quad q;
        q.picture = static_cast<int>(art), q.hides = false;
        if (r.covers) q.blend = Quad::Blend::Cover;
        q.corners = {{{r.at - side + up, c, {0.0f, 0.0f}}, {r.at - side - up, c, {0.0f, 1.0f}},
                      {r.at + side + up, c, {1.0f, 0.0f}}, {r.at + side - up, c, {1.0f, 1.0f}}}};
        add(q);
    }
}

// suck_arc_draw: on a ball around each ring, a piece of a band that lies askew and races around.
void Looks::arcs(const Vortex& vortex) {
    m_arc_scroll = std::remainder(m_arc_scroll - m_random.between(1.0f, 2.0f) * kDegree, 2.0f * kPi);
    for (std::size_t ring = 1; ring < kRings && vortex.strength()[ring] > kFull; ++ring) {
        float& turn = m_arc_turns[ring];
        turn = std::remainder(turn + m_random.between(17.0f, 25.0f) * kDegree, 2.0f * kPi);
        const Vec centre = vortex.centres()[ring], along = unit(centre - vortex.centres()[ring - 1]);
        const Vec across = unit(cross(kUp, along), {0.0f, 1.0f, 0.0f}), above = cross(along, across);
        const float radius = static_cast<float>(ring) * 0.17f + 0.35f, span = m_random.between(40.0f, 150.0f) * kDegree;
        const auto at = [&](float around, float latitude) {
            return centre + ((across * std::cos(around) + above * std::sin(around)) * std::cos(latitude) + along * std::sin(latitude)) * radius;
        };
        const int pieces = std::max(2, static_cast<int>(span / (20.0f * kDegree)));
        for (int i = 0; i < pieces; ++i) {
            const float from = static_cast<float>(i) / static_cast<float>(pieces), to = static_cast<float>(i + 1) / static_cast<float>(pieces);
            const float a = turn + span * from, b = turn + span * to;
            Quad q;
            q.picture = static_cast<int>(Art::Arc), q.hides = false;
            constexpr std::uint32_t kColour = 0x20604040;
            q.corners = {{{at(a, 15.0f * kDegree), kColour, {from, 0.0f}}, {at(a, 35.0f * kDegree), kColour, {from, 1.0f}},
                          {at(b, 15.0f * kDegree), kColour, {to, 0.0f}}, {at(b, 35.0f * kDegree), kColour, {to, 1.0f}}}};
            add(q);
        }
    }
}

// particle_sparkle_update and particle_burst_update have the same rule: halfway in six ticks, and the rest slowly.
void Looks::mouth(Vec muzzle) {
    const Vec to_eye = m_eye.at - muzzle, nearer = unit(to_eye, {}) * std::min(0.9f, length(to_eye) * 0.5f);
    const auto swell = [&](Art art, std::uint32_t colour, int life, float from, float to, float spin) {
        const Vec off = art == Art::Glint ? kUp * 0.05f : nearer;
        sprite_mote(muzzle + off, {}, {art, colour & 0xFFFFFF, life, static_cast<float>(colour >> 24), 0.0f, from, to, spin});
        m_motes.back().bursts = true;
    };
    const int burst = m_pace.ticks(20);
    swell(Art::Glint, 0xBF204080, 14, 0.1f, 5.25f, 4.0f);
    swell(Art::Glint, 0xBF2040A0, 14, 0.1f, 3.75f, -4.0f);
    swell(Art::Glint, 0xC0FFFFFF, 14, 0.1f, 2.625f, 4.0f);
    swell(Art::Glint, 0xB0FFFFFF, 14, 0.1f, 1.875f, -4.0f);
    swell(Art::Burst, 0x46787878, burst, 0.84f, 1.08f, 4.0f);
    swell(Art::Burst, 0x46787878, burst, 0.84f, 2.04f, -2.0f);
    swell(Art::Burst, 0x2D787878, burst, 1.8f, 2.4f, 2.0f);
}

// ---- the shots ----

// suck_shot_trail: a line of puffs from where it was to where it is, and for the first second a flame behind it.
void Looks::trail(const Shot& s) {
    const float distance = length(s.velocity);
    const bool strong = s.level >= 2;
    int count = static_cast<int>(distance / 0.1f);
    const Vec step = unit(s.at - s.before, unit(s.velocity)) * (distance / static_cast<float>(std::max(count, 1)));
    const float size = strong ? m_random.between(0.2f, 0.4f) : m_random.between(0.75f, 1.0f);
    if (strong) count = std::max(0, count - 5);
    Vec at = s.before;
    for (int i = 0; i < count; ++i) {
        const float spin = m_random.either_way(1.0f, 3.0f);
        const int life = m_random.whole(12, 15);
        const bool grey = m_random.coin();
        at = at + jitter(0.35f);
        // 10000 of 210000 a unit: how much it grows a tick.
        const int ticks = m_pace.ticks(life);
        sprite_mote(at, {}, {strong ? Art::Fire : Art::Smoke, grey ? 0x404040u : 0x404050u, ticks, grey ? 95.0f : 79.0f, 0.0f, size,
                             size + 10000.0f / 210000.0f * static_cast<float>(ticks), spin});
        at = at + step;
    }
    if (s.age >= m_pace.ticks(60) || !m_random.coin()) return;
    Vec way = s.velocity * -0.04f + jitter(m_pace.a_tick(6.0f));
    way.z += m_pace.a_tick(3.0f);
    const std::uint32_t colour = m_random.coin() ? 0x407FFF : 0x80DFFF;
    sprite_mote(s.at, way, {Art::Glint, colour, m_random.whole(8, 17), 127.0f, 0.0f, 0.45f, 0.05f, 2.0f, 0.0024f});
}

// agent_comet_update's smoke, and the glow of its tail.
void Looks::comet(const Shot& s) {
    const auto puffs = [&](int count, std::uint32_t colour, int life, float opacity, float size, int spins) {
        for (int i = 0; i < count; ++i) {
            const auto spin = static_cast<float>(m_random.whole(0, spins - 1));
            sprite_mote(s.at, {}, {Art::Smoke, colour, life, opacity, 0.0f, size, size * 0.9f, m_random.coin() ? spin : -spin, 0.0f, true});
        }
    };
    puffs(4, 0x204080, m_pace.pal ? 4 : 5, 48.0f, 1.0f, 5);
    puffs(3, 0x4080FF, 2, 64.0f, 0.75f, 3);
    puffs(2, 0xFFFFFF, 2, 96.0f, 0.5f, 3);
    ribbon({s.trail[0], 0.25f, 0x7F4080FF, 0.5f}, {s.trail[1], 0.18f, 0x504080FF, 0.5f}, Art::Glow, Quad::Blend::Add);
    ribbon({s.trail[1], 0.18f, 0x504080FF, 0.5f}, {s.trail[2], 0.05f, 0x00204080, 0.5f}, Art::Glow, Quad::Blend::Add);
    const auto shine = static_cast<std::uint32_t>(m_random.whole(0x3F, 0x7F));
    sprite(s.at, Art::Glow, shine << 24 | 0x4080FF, 0.45f, 0.1f, any_angle());
    sprite(s.at, Art::Glow, 0x7FFFFFFF, 0.18f, 0.12f, 0.0f);
    if (m_random.whole(0, 9) == 0) {
        const float x = m_random.between(-0.025f, 0.025f), y = m_random.between(-0.025f, 0.025f), z = m_random.between(0.0f, 0.025f);
        const float size = m_random.between(0.024f, 0.14f);
        sprite_mote(s.at + jitter(0.15f), unit(Vec{x, y, z}) * 0.05f, {Art::Spark, 0x80C0FF, m_pace.ticks(40), 77.0f, 77.0f, size, 0.0f, 0.0f});
    }
}

void Looks::ended(const ShotEvent& e, Blasts& blasts, Particles& particles) {
    if (e.kind == ShotEvent::Kind::Ricochets) {
        const Vec to_eye = m_eye.at - e.at;
        const float heading = std::atan2(to_eye.y, to_eye.x);
        for (int i = 0; i < 20; ++i) {
            const float fast = m_pace.a_tick(m_random.between(0.5f, 1.0f)), rise = m_random.between(0.0f, 80.0f * kDegree);
            const float turn = heading + m_random.either_way(0.0f, 80.0f * kDegree), size = m_random.between(0.05f, 0.2f);
            const Vec way = Vec{std::cos(turn) * std::cos(rise), std::sin(turn) * std::cos(rise), std::sin(rise)} * fast;
            const int life = m_pace.ticks(30);
            sprite_mote(e.at + jitter(0.2f), way, {Art::Ember, 0x7F7F7F, life, 127.0f, 0.0f, size, size + 500.0f / 210000.0f * static_cast<float>(life), m_random.either_way(1.0f, 2.0f)});
        }
        return;
    }
    if (!e.comet && falls_apart(e.thing)) {
        for (int i = 0; i < 12; ++i) {
            const float turn = any_angle(), out = m_random.between(3.0f, 6.0f), up = m_random.between(3.0f, 6.0f);
            particles.add(Debris{e.at + jitter(0.3f) + kUp * 0.3f, {std::cos(turn) * out, std::sin(turn) * out, up}, 60});
        }
        return;
    }
    Blast b;
    b.at = e.at;
    b.sparks = b.sparks2 = b.sparks3 = b.smoke = b.glares = 10, b.debris = 1;
    b.dome = true;
    if (e.comet) {
        b.scale = 0.9f;
        blasts.add(b, m_eye.at);
        for (int i = 0; i < 6; ++i) {
            const Vec way = unit(e.normal * m_random.between(0.1666667f, 0.3333333f) + jitter(0.15f)) * m_random.between(0.0333333f, 0.1f);
            const float size = m_random.between(0.024f, 0.14f);
            sprite_mote(e.at, way, {Art::Spark, 0x80C0FF, m_pace.ticks(40), 77.0f, 77.0f, size, 0.0f, 0.0f, 0.002f});
        }
        m_afterglows.push_back({e.at, m_pace.ticks(15)});
        return;
    }
    b.scale = 0.7f, b.spark_ring = true;
    if (e.level < 2) {
        if (m_random.coin()) {
            // Splashes of green and yellow. particle_spawn_three_phase, in its own times.
            for (int i = 0; i < 20; ++i) {
                Vec at = e.at + jitter(0.25f) + kUp * 0.25f;
                const float turn = any_angle(), out = m_pace.a_tick(m_random.between(1.0f, 8.0f)), up = m_pace.a_tick(m_random.between(2.0f, 6.0f));
                for (int k = 0; k < 10; ++k) {
                    const float size = m_random.between(0.5f, 1.5f);
                    const std::uint32_t colour = between_colours(0x00EEEE, 0x00FF90, m_random.between(0.0f, 1.0f));
                    const int life = 33 + static_cast<int>((m_random.between(5.0f, 25.0f) * 5.0f + 2.0f) / 6.0f);
                    at = at + jitter(0.125f);
                    sprite_mote(at, {std::cos(turn) * out, std::sin(turn) * out, up},
                                {Art::Smoke, colour, life, 127.0f, 0.0f, size * 0.125f, size * 0.065f, 0.0f, 0.2f / static_cast<float>(life), true});
                }
            }
            return;
        }
        b.colours = {0x388EF7, 0xFF6340, 0xFF7F40, 0xFF2040, 0xFF8F40, 0x7F6440, 0x7FFFA060, 0x28FF0000, 0xFF6430};
    }
    blasts.add(b, m_eye.at);
}

void Looks::shots(const Shots& shots, Blasts& blasts, Particles& particles) {
    for (const ShotEvent& e : shots.events()) ended(e, blasts, particles);
    for (const Shot& s : shots.all()) s.comet ? comet(s) : trail(s);
    for (const Afterglow& a : m_afterglows) {
        for (const auto& [part, low, high] : {std::array{1.0f, 63.0f, 95.0f}, std::array{0.75f, 79.0f, 111.0f}, std::array{0.5f, 95.0f, 127.0f}}) {
            const float size = m_random.between(0.75f, 1.2f) * part;
            sprite(a.at, Art::Glow, with_strength(0x103080, m_random.between(low, high)), size, 0.1f, any_angle());
        }
    }
}

void Looks::finish() { motes(); }

}  // namespace rac3::suck_cannon
