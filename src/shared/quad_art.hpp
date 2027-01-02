// SPDX-License-Identifier: GPL-3.0-or-later
// What a weapon's looks are drawn with where RAC2's own particles have other pictures than RAC3's: flat pieces that
// face the eye, and particles of this mod's own. `Art` is the weapon's list of pictures. No engine calls here.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/particles.hpp"
#include "shared/quads.hpp"
#include "shared/random.hpp"
#include "shared/shock.hpp"
#include "shared/vec.hpp"

namespace rac3 {

struct Eye {
    Vec at, forward, up;  // the last two are unit vectors
};

inline std::uint32_t with_strength(std::uint32_t colour, int strength) {
    return (colour & 0xFFFFFF) | static_cast<std::uint32_t>(std::clamp(strength, 0, 255)) << 24;
}
inline std::uint32_t with_strength(std::uint32_t colour, float strength) { return with_strength(colour, static_cast<int>(strength)); }

// `t` of the way from one colour to the other, strength and all.
inline std::uint32_t between_colours(std::uint32_t from, std::uint32_t to, float t) {
    std::uint32_t mixed = 0;
    for (int shift = 0; shift < 32; shift += 8) {
        const auto a = static_cast<float>(from >> shift & 0xFF), b = static_cast<float>(to >> shift & 0xFF);
        mixed |= static_cast<std::uint32_t>(std::clamp(a + (b - a) * t, 0.0f, 255.0f)) << shift;
    }
    return mixed;
}

template <class Art>
class QuadArt {
public:
    // Never more quads than `most` in one picture of the game. What is left out are the oldest particles.
    explicit QuadArt(std::size_t most) : m_most(most) {}

    const Quads& quads() const { return m_quads; }

protected:
    static constexpr float kPi = 3.1415927f;
    static constexpr float kMoteHalf = 0.70710678f;  // half a particle's side, of its size: measured for the Spitting Hydra's
    static constexpr float kSpin = 2.0f * kPi / 256.0f;

    // One of RAC3's particles that grows or shrinks and fades as it goes.
    struct Mote {
        Vec at, velocity;      // units a tick
        Art art = Art{};
        std::uint32_t colour = 0;
        int life = 0, age = 0;
        float opacity = 0.0f, opacity_end = 0.0f;
        float size = 0.0f, size_end = 0.0f;
        float angle = 0.0f, spin = 0.0f;
        float gravity = 0.0f, drag = 1.0f;
        bool turns_to = false;         // its colour goes to this one
        std::uint32_t colour_end = 0;
        bool smoke = false;            // covers what is behind it instead of adding light
        int delay = 0;                 // ticks until it is there
        bool bursts = false;           // RAC3's type 0x5C: see burst_at()
        bool flat = false;             // lies on the ground instead of facing the eye
    };
    struct Side {
        Vec at;
        float half;
        std::uint32_t colour;
        float u;
    };

    void clear_art() {
        m_quads.clear();
        m_motes.clear();
    }

    // At the start of a tick.
    void begin(const Eye& eye) {
        m_eye = eye;
        m_quads.clear();
        for (Mote& m : m_motes) {
            if (m.delay > 0) {
                --m.delay;
                continue;
            }
            m.at = m.at + m.velocity;
            m.velocity = m.velocity * m.drag;
            m.velocity.z -= m.gravity;
            m.angle += m.spin;
            ++m.age;
        }
        m_motes.erase(std::remove_if(m_motes.begin(), m_motes.end(), [](const Mote& m) { return m.age >= m.life; }), m_motes.end());
    }

    void add(const Quad& q) {
        if (m_quads.size() >= m_most) return;
        for (const Quad::Corner& c : q.corners) {
            if (dot(c.at - m_eye.at, m_eye.forward) < kNearest) return;
        }
        m_quads.push_back(q);
    }

    // A flat piece that faces the eye. What of it is behind the eye is cut off: a corner there would be drawn anywhere.
    void ribbon(const Side& from, const Side& to, Art art, Quad::Blend blend) {
        constexpr float kCut = 0.3f;
        Side a = from, b = to;
        const float depth_a = dot(a.at - m_eye.at, m_eye.forward), depth_b = dot(b.at - m_eye.at, m_eye.forward);
        if (depth_a < kCut && depth_b < kCut) return;
        if (depth_a < kCut || depth_b < kCut) {
            Side& near = depth_a < kCut ? a : b;
            const Side& far = depth_a < kCut ? b : a;
            const float n = std::min(depth_a, depth_b), f = std::max(depth_a, depth_b), t = (kCut - n) / (f - n);
            near.at = near.at + (far.at - near.at) * t;
            near.half += (far.half - near.half) * t;
            near.u += (far.u - near.u) * t;
        }
        const Vec side = unit(cross(a.at - m_eye.at, b.at - a.at), {0.0f, 0.0f, 1.0f});
        Quad q;
        q.picture = static_cast<int>(art), q.blend = blend, q.hides = false;
        q.corners = {{{a.at + side * a.half, a.colour, {a.u, 0.0f}}, {a.at - side * a.half, a.colour, {a.u, 1.0f}},
                      {b.at + side * b.half, b.colour, {b.u, 0.0f}}, {b.at - side * b.half, b.colour, {b.u, 1.0f}}}};
        add(q);
    }

    // fx_billboard: a square that faces the eye, `nearer` to it.
    void sprite(Vec at, Art art, std::uint32_t colour, float half, float nearer, float angle) {
        const Vec front = unit(m_eye.at - at), flat = unit(cross(front, m_eye.up), {0.0f, 1.0f, 0.0f});
        const Vec side = turned(flat, front, angle) * half, up = cross(side, front), middle = at + front * nearer;
        Quad q;
        q.picture = static_cast<int>(art), q.hides = false;
        q.corners = {{{middle - side + up, colour, {0.0f, 0.0f}}, {middle - side - up, colour, {0.0f, 1.0f}},
                      {middle + side + up, colour, {1.0f, 0.0f}}, {middle + side - up, colour, {1.0f, 1.0f}}}};
        add(q);
    }

    // fx_ring_fan: a bowl of light around `middle` with its floor at `middle` + `z`, darker from ring to ring.
    void fan(Vec middle, Vec x, Vec y, Vec z, Art art, std::uint32_t colour, int strength, int rings, float scroll) {
        constexpr int kSides = 10;
        const auto corner = [&](int i, int ring) {
            const float a = static_cast<float>(i % kSides) * 2.0f * kPi / kSides, down = static_cast<float>(ring) * kPi / 10.0f;
            const float left = 1.0f - static_cast<float>(ring) / static_cast<float>(rings);
            const auto part = [&](int shift) { return static_cast<std::uint32_t>(static_cast<float>(colour >> shift & 0xFF) * left) << shift; };
            return Quad::Corner{middle + x * (std::sin(down) * std::cos(a)) + y * (std::sin(down) * std::sin(a)) + z * std::cos(down),
                                with_strength(part(0) | part(8) | part(16), strength),
                                {static_cast<float>(i & 1), std::fmod(scroll, 1.0f) + 7.0f - static_cast<float>(ring)}};
        };
        Quad q;
        q.picture = static_cast<int>(art), q.hides = false;
        for (int ring = 0; ring < rings; ++ring) {
            for (int i = 0; i < kSides; ++i) {
                q.corners = {corner(i, ring), corner(i + 1, ring), corner(i, ring + 1), corner(i + 1, ring + 1)};
                add(q);
            }
        }
    }

    // The particles, flat to the screen as all such are. The newest ones are kept when there are too many.
    void motes() {
        const std::size_t room = m_most - std::min(m_most, m_quads.size());
        if (m_motes.size() > room) m_motes.erase(m_motes.begin(), m_motes.end() - static_cast<std::ptrdiff_t>(room));
        const Vec right = unit(cross(m_eye.forward, m_eye.up), {0.0f, 1.0f, 0.0f});
        for (const Mote& m : m_motes) {
            if (m.delay > 0) continue;
            const float t = static_cast<float>(m.age) / static_cast<float>(m.life);
            float size = m.size + (m.size_end - m.size) * t, opacity = m.opacity + (m.opacity_end - m.opacity) * t;
            if (m.bursts) burst_at(m, size, opacity);
            const std::uint32_t colour = with_strength(m.turns_to ? between_colours(m.colour, m.colour_end, t) : m.colour, opacity);
            constexpr Vec kUp = {0.0f, 0.0f, 1.0f};
            const Vec side = (m.flat ? turned({1.0f, 0.0f, 0.0f}, kUp, m.angle) : turned(right, m_eye.forward, m.angle)) * (size * kMoteHalf);
            const Vec up = cross(side, m.flat ? kUp * -1.0f : m_eye.forward);
            Quad q;
            q.picture = static_cast<int>(m.art), q.hides = false;
            if (m.smoke) q.blend = Quad::Blend::Cover;
            q.corners = {{{m.at - side + up, colour, {0.0f, 0.0f}}, {m.at - side - up, colour, {0.0f, 1.0f}},
                          {m.at + side + up, colour, {1.0f, 0.0f}}, {m.at + side - up, colour, {1.0f, 1.0f}}}};
            add(q);
        }
    }

    // shock_arc_draw with shock_ribbon_draw: lightning between enemies.
    void shock_arcs(const std::vector<Arc>& arcs, Random& random, Art band, Art star, Particles& particles) {
        constexpr std::size_t kPoints = 24;
        constexpr float kDegree = 0.017453292f;
        // With many at once every other point does.
        const std::size_t step = arcs.size() > 6 ? 2 : 1;
        for (const Arc& a : arcs) {
            if (a.struck) {
                const Vec to_eye = m_eye.at - a.to;
                const float heading = std::atan2(to_eye.y, to_eye.x);
                for (int i = 0; i < 10; ++i) {
                    const float turn = heading + random.between(-60.0f, 60.0f) * kDegree, fast = random.between(0.05f, 3.0f);
                    const auto off = [&] { return random.either_way(0.0f, 0.15f); };
                    Glint g;
                    g.at = a.to + Vec{off(), off(), off()};
                    g.velocity = Vec{std::cos(turn) * fast, std::sin(turn) * fast, random.between(1.0f, 5.0f)};
                    g.ticks = random.coin() ? 60 : 40;
                    const float size = random.between(0.5f, 2.0f);
                    g.spin = random.coin() ? 1 : -1;
                    g.colour = 0x800000, g.opacity = 0x7F, g.size = size * 0.3f, g.size_end = size;
                    particles.add(g);
                    g.colour = 0x7F7F7F, g.spin = -g.spin, g.size = size * 0.21f, g.size_end = size * 0.7f;
                    particles.add(g);
                }
            }
            std::array<Vec, kPoints> points;
            const auto jitter = [&] { return random.between(-1.0f, 1.0f); };
            for (std::size_t i = 0; i < kPoints; ++i) {
                points[i] = cubic(a.from, a.to, a.from + a.from_bend, a.to + a.to_bend, static_cast<float>(i) / static_cast<float>(kPoints - 1)) +
                            unit(Vec{jitter(), jitter(), jitter()}) * 0.075f;
            }
            const int strength = a.left > 0 || a.stays >= 10 ? random.whole(64, 128) : random.whole(0, 64);
            const std::uint32_t core = with_strength(0x7F7F7F, strength), glow = with_strength(0xFF0000, strength / 3);
            for (std::size_t i = 0; i + step < kPoints; i += step) {
                const float u = std::fmod(static_cast<float>(i) * 0.33f, 1.0f);
                ribbon({points[i], 0.05f, core, 0.0f}, {points[i + step], 0.05f, core, 1.0f}, band, Quad::Blend::Add);
                ribbon({points[i], 0.2f, glow, u}, {points[i + step], 0.2f, glow, u + 0.33f * static_cast<float>(step)}, band, Quad::Blend::Add);
            }
            if (a.left > 0) continue;
            for (const std::uint32_t colour : {0x103080u, 0xFFFFFFu}) {
                sprite(a.to, star, with_strength(colour, random.whole(80, 96)), 0.5f, 0.1f, random.between(-kPi, kPi));
            }
        }
    }

    Eye m_eye;
    Quads m_quads;
    std::vector<Mote> m_motes;

private:
    static constexpr float kNearest = 0.05f;  // units ahead of the eye

    // particle_burst_update: halfway in six ticks, and the rest slowly.
    static void burst_at(const Mote& m, float& size, float& opacity) {
        const float middle = (m.size + m.size_end) * 0.5f;
        if (m.age < 6) {
            const float t = static_cast<float>(m.age) / 5.0f;
            size = m.size + (middle - m.size) * t, opacity = m.opacity * (1.0f - 0.5f * t);
        } else {
            const float t = static_cast<float>(m.life - m.age) / static_cast<float>(std::max(1, m.life - 6));
            size = m.size_end + (middle - m.size_end) * t, opacity = m.opacity * 0.5f * t;
        }
    }

    std::size_t m_most;
};

}  // namespace rac3
