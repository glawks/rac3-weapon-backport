// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/shock_blaster/looks.hpp"

#include <algorithm>
#include <cmath>

namespace rac3::shock_blaster {

namespace {
constexpr float kPi = 3.1415927f;
constexpr float kNearest = 0.05f;         // units ahead of the eye
constexpr float kMoteHalf = 0.70710678f;  // half a particle's side, of its size: measured for the Spitting Hydra's
constexpr float kSpin = 2.0f * kPi / 256.0f;

std::uint32_t with_strength(std::uint32_t colour, int strength) {
    return (colour & 0xFFFFFF) | static_cast<std::uint32_t>(std::clamp(strength, 0, 255)) << 24;
}
std::uint32_t with_strength(std::uint32_t colour, float strength) { return with_strength(colour, static_cast<int>(strength)); }
}  // namespace

void Looks::clear() {
    m_quads.clear();
    m_motes.clear();
    m_tracers.clear();
    m_spokes.clear();
    m_flash = 0.0f;
}

void Looks::tick(const Blaster& b, bool in_hand, std::size_t level, const Eye& eye, Particles& particles) {
    m_eye = eye;
    m_quads.clear();
    m_flash = 0.0f;
    for (Mote& m : m_motes) {
        m.at = m.at + m.velocity;
        m.velocity = m.velocity * m.drag;
        m.velocity.z -= m.gravity;
        m.angle += m.spin;
        ++m.age;
    }
    m_motes.erase(std::remove_if(m_motes.begin(), m_motes.end(), [](const Mote& m) { return m.age >= m.life; }), m_motes.end());
    for (Spoke& r : m_spokes) r.at = r.at + r.velocity, --r.ticks;
    m_spokes.erase(std::remove_if(m_spokes.begin(), m_spokes.end(), [](const Spoke& r) { return r.ticks <= 0; }), m_spokes.end());

    if (b.flash().any) burst(b, particles);
    trace(b, particles);
    tracers();
    if (in_hand) {
        if (b.charging()) charge(b);
        if (b.rings() > 0) rings(b);
        if (b.beam() > 0) beam(b);
        if (b.spokes() > 0 || b.trail() > 0) shot(b, particles);
        lamps(b, level);
    }
    arcs(b, particles);
    spokes();
    motes();
}

// ---- what is drawn with ----

void Looks::add(const Quad& q) {
    if (m_quads.size() >= kMostQuads) return;
    for (const Quad::Corner& c : q.corners) {
        if (dot(c.at - m_eye.at, m_eye.forward) < kNearest) return;
    }
    m_quads.push_back(q);
}

// A flat piece that faces the eye. What of it is behind the eye is cut off: a corner there would be drawn anywhere.
void Looks::ribbon(const Side& from, const Side& to, Art art, Quad::Blend blend) {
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
void Looks::sprite(Vec at, Art art, std::uint32_t colour, float half, float nearer, float angle) {
    const Vec front = unit(m_eye.at - at), flat = unit(cross(front, m_eye.up), {0.0f, 1.0f, 0.0f});
    const Vec side = turned(flat, front, angle) * half, up = cross(side, front), middle = at + front * nearer;
    Quad q;
    q.picture = static_cast<int>(art), q.hides = false;
    q.corners = {{{middle - side + up, colour, {0.0f, 0.0f}}, {middle - side - up, colour, {0.0f, 1.0f}},
                  {middle + side + up, colour, {1.0f, 0.0f}}, {middle + side - up, colour, {1.0f, 1.0f}}}};
    add(q);
}

// fx_ring_fan: a bowl of light around `middle` with its floor at `middle` + `z`, darker from ring to ring.
void Looks::fan(Vec middle, Vec x, Vec y, Vec z, Art art, std::uint32_t colour, int strength, int rings, float scroll) {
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

// Flat to the screen, as all such particles are. The newest ones are kept when there are too many.
void Looks::motes() {
    const std::size_t room = kMostQuads - std::min(kMostQuads, m_quads.size());
    if (m_motes.size() > room) m_motes.erase(m_motes.begin(), m_motes.end() - static_cast<std::ptrdiff_t>(room));
    const Vec right = unit(cross(m_eye.forward, m_eye.up), {0.0f, 1.0f, 0.0f});
    for (const Mote& m : m_motes) {
        const float t = static_cast<float>(m.age) / static_cast<float>(m.life);
        const std::uint32_t colour = with_strength(m.colour, m.opacity + (m.opacity_end - m.opacity) * t);
        const Vec side = turned(right, m_eye.forward, m.angle) * ((m.size + (m.size_end - m.size) * t) * kMoteHalf), up = cross(side, m_eye.forward);
        Quad q;
        q.picture = static_cast<int>(m.art), q.hides = false;
        q.corners = {{{m.at - side + up, colour, {0.0f, 0.0f}}, {m.at - side - up, colour, {0.0f, 1.0f}},
                      {m.at + side + up, colour, {1.0f, 0.0f}}, {m.at + side - up, colour, {1.0f, 1.0f}}}};
        add(q);
    }
}

// ---- the charge ----

// particle_spawn_sprite as the charge and the beam have it: it turns and rises.
void Looks::sparkle(Vec at, std::uint32_t colour, float opacity, int life, float size, float size_end, Art art) {
    Mote m;
    m.at = at, m.art = art, m.colour = colour, m.life = ticks(life);
    m.opacity = opacity;
    m.size = size, m.size_end = size_end;
    m.angle = any_angle(), m.spin = -kSpin * static_cast<float>(m_random.whole(1, 3));
    m.gravity = gravity(-0.000277777785f);
    m_motes.push_back(m);
}

void Looks::charge(const Blaster& b) {
    const Vec at = b.stance().muzzle;
    const int charge = b.charge();
    const auto life = [&] { return m_random.whole(10, 20); };
    if (!b.charged()) {
        const auto c = static_cast<std::uint32_t>(std::max(charge, 0));
        const std::uint32_t colour = b.cannon() ? (0xFF - c) << 16 | (c + 0x80) << 8 | 0x20 : (c + 0x20) << 16 | 0x8000 | (0xFF - c / 2);
        for (int i = 0; i < 2; ++i) sparkle(at, colour, static_cast<float>(charge / 3), life(), 0.1f, 0.55f, any_bolt());
        return;
    }
    if (!b.cannon()) {
        for (int i = 0; i < 2; ++i) sparkle(at, 0x965050, 64.0f, life(), 0.2f, 0.85f, any_bolt());
        return;
    }
    for (int i = 0; i < 2; ++i) sparkle(at, 0x965050, 64.0f, life(), 0.4f, 1.05f, any_bolt());
    Vec off = at;
    for (int i = 0; i < 2; ++i) {
        off = off + Vec{m_random.between(-0.2f, 0.2f), m_random.between(-0.2f, 0.2f), m_random.between(-0.2f, 0.2f)};
        sparkle(off, 0x505096, 64.0f, life(), 0.4f, 1.05f, static_cast<Art>(static_cast<int>(Art::Flare1) + m_random.whole(0, 2)));
    }
    const float z = m_random.between(-1.0f, 1.0f), a = any_angle(), flat = std::sqrt(std::max(0.0f, 1.0f - z * z));
    const Vec way = {flat * std::cos(a), flat * std::sin(a), z};
    m_spokes.push_back({at + way * m_random.between(0.025f, 0.15f), way * -speed(0.0125f), ticks(15)});
}

// particle_update_ray: a thin line from its head, near the muzzle, out to its tip.
void Looks::spokes() {
    for (const Spoke& r : m_spokes) {
        const Vec tip = r.at - unit(r.velocity) * 1.35f;
        const Vec side = unit(cross(m_eye.at - r.at, r.at - tip), {0.0f, 0.0f, 1.0f}) * 0.013f;
        const std::uint32_t colour = with_strength(0xFFFFFF, !m_pal && r.ticks < 3 ? r.ticks * 127 / 3 : 0x64);
        Quad q;
        q.picture = static_cast<int>(Art::Ray), q.hides = false;
        q.corners = {{{r.at - side, colour, {0.0f, 0.0f}}, {tip - side, colour, {0.0f, 1.0f}},
                      {r.at + side, colour, {1.0f, 0.0f}}, {tip + side, colour, {1.0f, 1.0f}}}};
        add(q);
    }
}

// ---- a shot ----

void Looks::burst(const Blaster& b, Particles& particles) {
    m_at = b.flash().at, m_aim = b.flash().aim;
    m_burst_angle = any_angle(), m_turn_a = any_angle(), m_turn_b = any_angle();
    const Vec drift = b.stance().moves;  // units a tick
    const float second = m_pal ? 50.0f : 60.0f;
    const Stance& s = b.stance();
    const Vec tilted = unit(s.x * 0.3f - s.y);
    for (int i = 0; i < 20; ++i) {
        const auto off = [&] { return m_random.either_way(0.0f, 0.3f); };
        Puff p;
        p.at = m_at + m_aim * 0.4f + Vec{off(), off(), off()};
        p.velocity = drift * second;
        p.ticks = 60;
        p.colour = 0x7FFFFFFF;
        p.opacity = 0x30;
        p.life = Puff::Life::ComesAndFades;
        p.come_ticks = 5;
        p.spin = m_random.coin() ? 1 : -1;
        p.growth_min = 1.0f, p.growth_max = 1.01f;
        p.size = m_random.between(0.2f, 0.75f);
        particles.add(p);

        Mote e;
        e.at = m_at;
        e.velocity = turned(tilted, m_aim, static_cast<float>(i) * kPi / 10.0f) * speed(m_random.between(0.2f, 0.267f)) + drift * 1.7f;
        e.art = b.cannon() ? Art::BlueFire : Art::Ember;
        e.colour = 0x404040, e.life = ticks(6), e.opacity = 127.0f;
        e.size = e.size_end = m_random.between(0.2f, 1.75f);
        e.angle = any_angle(), e.drag = 0.95f;
        m_motes.push_back(e);
    }
    if (b.cannon()) return;
    for (int i = 0; i < 2; ++i) {
        const auto off = [&] { return m_random.either_way(0.0f, 1.0f); };
        Spark f;
        f.at = m_at;
        f.velocity = m_aim * m_random.between(8.0f, 12.0f) + unit(Vec{off(), off(), off()}) * m_random.between(3.5f, 5.25f);
        f.ticks = m_random.whole(60, 120);
        f.colour = 0x4F007FFF, f.colour_end = 0x1F00007F;
        f.size = 0.5f * 40000.0f / 210000.0f;
        f.gravity = 0.00405555591f;
        f.trail = true;
        particles.add(f);
    }
}

// shock_blaster_shot_draw, and the cannon's.
void Looks::shot(const Blaster& b, Particles& particles) {
    const bool cannon = b.cannon();
    const Vec up = b.stance().up, at = m_at, front = unit(m_eye.at - at);
    if (b.spokes() > 0) {
        const float part = static_cast<float>(b.spokes()) / static_cast<float>(kSpokeTicks);
        const std::uint32_t colour = with_strength(cannon ? 0xFF4020 : 0x2040FF, part * 255.0f);
        Vec way = turned(up * 4.0f, front, m_burst_angle);
        for (int i = 0; i < 8; ++i) {
            const Vec side = unit(cross(front, way)), near = side * 0.1f, far = side * 0.5f;
            Quad q;
            q.picture = static_cast<int>(Art::Specks), q.hides = false;
            q.corners = {{{at + near, colour, {0.5f, 0.0f}}, {at - near, colour, {0.5f, 1.0f}},
                          {at + way + far, colour, {1.0f, 0.0f}}, {at + way - far, colour, {1.0f, 1.0f}}}};
            add(q);
            way = turned(way, front, kPi / 4.0f);
        }
        if (cannon || b.stocked()) {
            for (int i = 0; i < 40; ++i) {
                const float a = any_angle();
                const auto off = [&] { return m_random.either_way(0.0f, 0.15f); };
                Flame f;
                f.at = b.stance().gun + Vec{off(), off(), -0.3f};
                f.velocity = Vec{std::cos(a), std::sin(a), 0.0f} * 10.0f;
                f.ticks = m_random.whole(10, 30);
                f.colour = 0x707070;
                f.spin = -2;
                f.opacity = cannon ? 0x40 : 0x30, f.opacity_end = 0;
                f.size = 0.3f, f.size_end = 0.8f;
                f.picture = {0x17, 0, true};
                particles.add(f);
            }
        }
    }
    const float left = static_cast<float>(b.trail()) / static_cast<float>(b.times().flash);
    m_turn_a += 2.0f * kDegree, m_turn_b -= 2.5f * kDegree;
    if (left > 0.0f) {
        const Vec middle = at + m_aim * (16.0f - 16.0f * left);
        const std::uint32_t colour = with_strength(cannon ? 0xFF8080 : 0x8080FF, left * 20.0f);
        for (const float turn : {m_turn_a, m_turn_b}) sprite(middle, Art::Ring, colour, 20.0f + (1.5f - 20.0f) * left, 0.0f, turn);
    }
    if (b.glow() > 0) {
        const float glow = static_cast<float>(b.glow()) / static_cast<float>(b.times().glow);
        sprite(m_eye.at + unit(at - m_eye.at) * 0.1f, Art::Halo, with_strength(0x808080, glow * 255.0f), 0.04f, 0.0f, 0.0f);
        m_flash = glow * 32.0f / 128.0f * 0.5f;
    }
}

// The pellets that were shot in this tick.
void Looks::trace(const Blaster& b, Particles& particles) {
    for (const Ray& r : b.rays()) {
        Tracer t;
        const Vec way = unit(r.to - r.from, b.stance().aim);
        t.tail = r.from - way * 1.5f, t.end = r.to, t.velocity = way * speed(0.13333334f);
        t.off = r.off, t.big = b.big();
        t.life = t.left = ticks(t.big ? 20 : 15);
        m_tracers.push_back(t);
        // shock_blaster_ray_end: towards the eye.
        const Vec to_eye = m_eye.at - r.to;
        const float heading = std::atan2(to_eye.y, to_eye.x);
        for (int i = 0; i < 15; ++i) {
            const float turn = heading + m_random.either_way(0.0f, 80.0f * kDegree), rise = m_random.between(0.0f, 80.0f * kDegree);
            Ember e;
            e.at = r.to;
            e.velocity = Vec{std::cos(turn) * std::cos(rise), std::sin(turn) * std::cos(rise), std::sin(rise)} * m_random.between(0.5f, 1.0f);
            e.ticks = 30;
            e.opacity = 0x7F;
            e.colour = b.cannon() ? 0xFF8040 : 0x7F7F7F;
            e.spin = m_random.coin() ? 1 : -1;
            e.size = m_random.between(0.05f, 0.2f);
            e.growth = 500.0f;
            e.w = 0.0f;
            particles.add(e);
        }
    }
}

// shock_blaster_ray_update and shock_blaster_ray_ribbon.
void Looks::tracers() {
    for (Tracer& t : m_tracers) --t.left;
    m_tracers.erase(std::remove_if(m_tracers.begin(), m_tracers.end(), [](const Tracer& t) { return t.left <= 0; }), m_tracers.end());
    for (Tracer& t : m_tracers) {
        t.tail = t.tail + t.velocity;
        const float part = static_cast<float>(t.left) / static_cast<float>(t.life);
        const Vec middle = t.end + (t.tail - t.end) * 0.5f;
        const Side end = {t.end, 1.4f, with_strength(t.big ? 0x804020 : 0x4080FF, part * (t.big ? 96.0f : 64.0f)), t.scroll};
        const Side half = {middle, 0.6f, t.big ? with_strength(0x804020, part * 96.0f) : with_strength(0x909090, part * 64.0f), t.scroll + 1.0f};
        const Side again = {middle, 0.6f, half.colour, t.scroll}, tail = {t.tail, 0.6f, t.big ? 0x204080u : 0x804020u, t.scroll + 1.0f};
        ribbon(end, half, Art::Wave, Quad::Blend::Cover);
        ribbon(again, tail, Art::Wave, Quad::Blend::Cover);
        t.scroll = std::fmod(t.scroll + 0.1f, 1.0f);
        const std::uint32_t core = t.big ? 0xFF4000 : 0x0040FF;
        ribbon({t.end, 0.6f, with_strength(core, part * (t.big ? 96.0f : 64.0f)), 0.0f}, {t.tail, 0.6f, core, 1.0f}, Art::Soft, Quad::Blend::Add);

        // Two flares at its end, and flames along it.
        const Vec way = unit(t.velocity), head = t.end - way * 0.5f;
        const float turn = any_angle();
        for (int i = 0; i < 2; ++i) {
            Mote m;
            m.at = head, m.art = Art::Glint, m.life = 2;
            m.colour = t.big ? 0x802020 : i == 0 ? 0x202080 : 0x204080;
            m.opacity = 32.0f, m.opacity_end = 16.0f;
            m.size = m.size_end = 2.0f, m.angle = turn + static_cast<float>(i) * kPi;
            m_motes.push_back(m);
        }
        for (int i = 0; i < 2; ++i) {
            const float along = m_random.between(0.0f, 1.0f);
            const auto off = [&] { return m_random.either_way(0.0f, 0.04f); };
            Mote m;
            m.at = t.tail + (head - t.tail) * along + Vec{off(), off(), off()};
            m.velocity = t.velocity;
            m.art = t.big ? Art::BlueFire : Art::Fire;
            m.life = std::max(1, ticks(std::clamp(static_cast<int>(along * 20.0f - t.off), 2, 9)));
            m.opacity = 48.0f;
            m.angle = any_angle();
            if (!t.big) m.gravity = gravity(t.off * 5.0f * 0.000277777785f);
            for (const float size : {1.8f - t.off * 0.05f, (1.8f - t.off * 0.05f) * 0.5f}) {
                m.size = size, m.size_end = size * 0.2f;
                m.colour = t.big || m.size < (1.8f - t.off * 0.05f) ? 0x808080 : 0xFF1010;
                m_motes.push_back(m);
            }
        }
    }
}

// shock_blaster_charge_rings and shock_cannon_flash_draw: both narrow again, and by the end are inside out.
void Looks::rings(const Blaster& b) {
    const Stance& s = b.stance();
    const int left = b.rings(), all = b.times().rings, grow = b.times().rings_grow;
    const auto grown = static_cast<float>(std::min(all - left, all - grow)), shrunk = static_cast<float>(std::max(0, grow - left));
    const float high = 1.0f + 0.3f * grown - 0.2f * shrunk, wide = 1.0f + 0.5f * grown - 0.3f * shrunk;
    const Vec way = b.cannon() ? s.y * -1.0f : s.ahead, side = unit(cross(s.up, way), {0.0f, 1.0f, 0.0f}), up = cross(way, side);
    const Vec middle = s.tip + way * 5.0f, floor = way * -5.0f;
    m_scroll = std::fmod(m_scroll + 0.2f, 1.0f);
    fan(middle, up * high, side * wide, floor, Art::Wave, 0xFF8080, left * 5, 4, m_scroll);
    fan(middle, up * (high * high * 1.25f), side * (wide * wide * 1.25f), floor, Art::Halo, b.cannon() ? 0xBF0530 : 0xFFC480, left * 3, 2, m_scroll);
}

// ---- V5's beam ----

void Looks::beam(const Blaster& b) {
    const Stance& s = b.stance();
    const int left = b.beam(), all = b.times().beam, grow = b.times().beam_grows;
    const auto grown = static_cast<float>(std::min(all - left, all - grow)), shrunk = static_cast<float>(std::max(0, grow - left));

    // shock_cannon_domes_draw.
    const Vec way = s.first_person ? s.aim : s.ahead, side = unit(cross(s.up, way), {0.0f, 1.0f, 0.0f}), up = cross(way, side);
    const float high = 1.0f + 0.1f * grown - 0.075f * shrunk, wide = 1.0f + 0.1f * grown - 0.125f * shrunk;
    const Vec middle = s.tip + way * 14.5f, floor = way * -15.0f;
    const float steps[3] = {0.15f, 0.1f, 0.05f};
    for (int i = 0; i < 3; ++i) m_scrolls[i] = std::fmod(m_scrolls[i] + steps[i], 1.0f);
    const auto dome = [&](float turn, float size, Art art, std::uint32_t colour, int strength, int rings, float scroll) {
        fan(middle, turned(up * high, way, turn) * size, turned(side * wide, way, turn) * size, floor, art, colour, strength, rings, scroll);
    };
    dome(kPi / 4.0f, 1.0f, Art::Wave, 0x804020, left * 2, 8, m_scrolls[0]);
    dome(-kPi / 4.0f, 1.0f, Art::Wave, 0x801040, left * 2, 8, m_scrolls[1]);
    dome(-kPi / 4.0f, 1.0f, Art::Wave, 0x804010, left * 2, 8, m_scrolls[2]);
    dome(-kPi / 4.0f, 1.1f, Art::Lava, 0xD20A40, left, 6, m_scrolls[1]);

    // fx_beam_rings, whose layers RAC3 draws twice a tick.
    const int age = all - left, fade = ticks(10), ends = m_pal ? 8 : 10;
    const float half = left < ends ? static_cast<float>(left) / static_cast<float>(ends)
                       : age < fade ? static_cast<float>(age) / static_cast<float>(fade) * 1.25f : 1.0f;
    m_beam_scroll[0] = std::fmod(m_beam_scroll[0] + speed(0.08f), 1.0f), m_beam_scroll[1] = std::fmod(m_beam_scroll[1] + speed(0.042f), 1.0f);
    constexpr float kFirst = 0.55f, kPiece = 8.4f, kRepeat = 1.2f;
    float from = 0.0f;
    while (from < kBeamReach - 0.05f) {
        const float to = from <= 0.0f ? kFirst : std::min(from + kPiece, kBeamReach), size = from <= 0.0f ? half * 0.5f : half;
        // Each piece's picture goes on from the last one's, but stays small.
        const auto layer = [&](std::uint32_t colour, float scroll) {
            const float u = std::fmod(from / kRepeat, 1.0f) + 1.0f - scroll;
            ribbon({s.tip + s.aim * from, size, colour, u}, {s.tip + s.aim * to, size, colour, u + (to - from) / kRepeat}, Art::Beam, Quad::Blend::Add);
        };
        for (int twice = 0; twice < 2; ++twice) {
            layer(0x7F804020, m_beam_scroll[0]);
            layer(0x7FFF4020, m_beam_scroll[1]);
        }
        from = to;
    }
    for (int i = 0; i < 5; ++i) {
        sparkle(s.tip + s.aim * m_random.between(0.0f, kBeamReach), 0x804020, 80.0f, m_random.whole(10, 18), 0.8f, 1.5f, any_bolt());
    }
    sparkle(s.tip, 0x804020, 80.0f, m_random.whole(10, 18), 0.3f, 1.0f, any_bolt());
}

// ---- the lightning between enemies ----

// shock_arc_draw with shock_ribbon_draw.
void Looks::arcs(const Blaster& b, Particles& particles) {
    constexpr std::size_t kPoints = 24;
    // With many at once every other point does.
    const std::size_t step = b.arcs().size() > 6 ? 2 : 1;
    for (const Arc& a : b.arcs()) {
        if (a.struck) {
            const Vec to_eye = m_eye.at - a.to;
            const float heading = std::atan2(to_eye.y, to_eye.x);
            for (int i = 0; i < 10; ++i) {
                const float turn = heading + m_random.between(-60.0f, 60.0f) * kDegree, fast = m_random.between(0.05f, 3.0f);
                const auto off = [&] { return m_random.either_way(0.0f, 0.15f); };
                Glint g;
                g.at = a.to + Vec{off(), off(), off()};
                g.velocity = Vec{std::cos(turn) * fast, std::sin(turn) * fast, m_random.between(1.0f, 5.0f)};
                g.ticks = m_random.coin() ? 60 : 40;
                const float size = m_random.between(0.5f, 2.0f);
                g.spin = m_random.coin() ? 1 : -1;
                g.colour = 0x800000, g.opacity = 0x7F, g.size = size * 0.3f, g.size_end = size;
                particles.add(g);
                g.colour = 0x7F7F7F, g.spin = -g.spin, g.size = size * 0.21f, g.size_end = size * 0.7f;
                particles.add(g);
            }
        }
        std::array<Vec, kPoints> points;
        const auto jitter = [&] { return m_random.between(-1.0f, 1.0f); };
        for (std::size_t i = 0; i < kPoints; ++i) {
            points[i] = cubic(a.from, a.to, a.from + a.from_bend, a.to + a.to_bend, static_cast<float>(i) / static_cast<float>(kPoints - 1)) +
                        unit(Vec{jitter(), jitter(), jitter()}) * 0.075f;
        }
        const int strength = a.left > 0 || a.stays >= 10 ? m_random.whole(64, 128) : m_random.whole(0, 64);
        const std::uint32_t core = with_strength(0x7F7F7F, strength), glow = with_strength(0xFF0000, strength / 3);
        for (std::size_t i = 0; i + step < kPoints; i += step) {
            const float u = std::fmod(static_cast<float>(i) * 0.33f, 1.0f);
            ribbon({points[i], 0.05f, core, 0.0f}, {points[i + step], 0.05f, core, 1.0f}, Art::Band, Quad::Blend::Add);
            ribbon({points[i], 0.2f, glow, u}, {points[i + step], 0.2f, glow, u + 0.33f * static_cast<float>(step)}, Art::Band, Quad::Blend::Add);
        }
        if (a.left > 0) continue;
        for (const std::uint32_t colour : {0x103080u, 0xFFFFFFu}) {
            sprite(a.to, Art::Star, with_strength(colour, m_random.whole(80, 96)), 0.5f, 0.1f, any_angle());
        }
    }
}

// ---- the gun ----

// The lights hero_hand_item_glow puts on it each tick, more at each level.
void Looks::lamps(const Blaster& b, std::size_t level) {
    const Stance& s = b.stance();
    const auto lamp = [&](Vec place, float size, std::uint32_t colour) {
        sprite(s.gun + s.x * place.x + s.y * place.y + s.z * place.z, Art::Lamp, colour, size * kMoteHalf, 0.2f, 0.0f);
    };
    lamp({0.31f, 0.12f, 0.0f}, 0.275f, 0x3F804020);
    if (level == 0) return;
    const bool last = level + 1 >= kLevels;
    for (const float z : {0.2f, -0.15f}) lamp({0.27f, last ? -1.08f : -1.1f, z}, 0.2f, last ? 0x3F806020 : 0x2F806020);
    if (level >= 2 && !last) lamp({0.5f, -0.4f, 0.0f}, 0.2f, 0x3F804020);
}

}  // namespace rac3::shock_blaster
