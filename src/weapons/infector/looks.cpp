// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/infector/looks.hpp"

#include <algorithm>
#include <cmath>

namespace rac3::infector {

namespace {
constexpr float kDegree = 0.017453292f;
constexpr float kInTheEye = 1.0f;  // units: what is on the gun is not seen in first person
constexpr float kParticle = 1.0f / 210000.0f;
constexpr std::size_t kMostBubbles = 200;
constexpr float kSprayGravity = 0.00138888892f;
}  // namespace

void Looks::clear() {
    clear_art();
    m_bubbles.clear();
    m_rings.clear();
}

void Looks::start(const Eye& eye, Vec hero) {
    begin(eye);
    m_hero = hero;
    ++m_ticks;
    // particle_update_bubble.
    const float rises = m_pace.a_tick(1.3f), change = m_pace.gravity(0.00138888892f);
    for (Bubble& b : m_bubbles) {
        --b.left;
        if (b.at.z > b.top) {
            b.velocity.z = 0.0f;
            b.left = std::min(b.left, m_pace.ticks(12));
        } else if (b.at.z + 0.866666675f > b.top && one_in(20)) {
            b.left = std::min(b.left, m_pace.ticks(12));
        }
        b.size = std::min(b.size + 840.0f * kParticle, b.most);
        b.velocity.x *= 0.97f, b.velocity.y *= 0.97f;
        b.at = b.at + b.velocity;
        b.velocity.z += std::clamp(rises - b.velocity.z, -change, change);
        b.sway += b.sway_speed;
    }
    m_bubbles.erase(std::remove_if(m_bubbles.begin(), m_bubbles.end(), [](const Bubble& b) { return b.left <= 0; }), m_bubbles.end());
    for (Ring& r : m_rings) ++r.age, r.half *= r.growth;
    m_rings.erase(std::remove_if(m_rings.begin(), m_rings.end(), [](const Ring& r) { return r.age * 5 >= 128; }), m_rings.end());
}

Vec Looks::any_way(float least, float most) {
    const float x = m_random.between(-1.0f, 1.0f), y = m_random.between(-1.0f, 1.0f), z = m_random.between(-1.0f, 1.0f);
    return unit({x, y, z}) * m_random.between(least, most);
}

void Looks::sprite_mote(Vec at, Vec velocity, const Sprite& s) {
    Mote m;
    m.at = at, m.velocity = velocity;
    m.art = s.art, m.colour = s.colour;
    m.life = std::max(1, m_pace.ticks(s.life));
    m.opacity = static_cast<float>(s.opacity), m.opacity_end = static_cast<float>(s.opacity_end);
    m.size = s.size * kParticle, m.size_end = s.size_end * kParticle;
    m.angle = any_angle(), m.spin = static_cast<float>(s.spin) * kSpin;
    m.gravity = m_pace.gravity(s.gravity);
    m.smoke = m_random.coin();
    m_motes.push_back(m);
}

// particle_spawn_spark: white that turns green, shrinking as it falls.
void Looks::green_spark(Vec at, Vec velocity, float gravity) {
    const float size = m_random.between(5000.0f, 30000.0f);
    const int life = std::min(m_pace.ticks(80), static_cast<int>(size / 100.0f));
    Mote m;
    m.at = at, m.velocity = velocity;
    m.art = Art::Spark, m.colour = 0xFFFFFF, m.turns_to = true, m.colour_end = 0x00FF00;
    m.life = life;
    m.opacity = 77.0f, m.opacity_end = 77.0f;
    m.size = size * kParticle, m.size_end = (size - 100.0f * static_cast<float>(life)) * kParticle;
    m.gravity = m_pace.gravity(gravity);
    m_motes.push_back(m);
}

// particle_spawn_gas_cloud: flat on the ground, somewhere around `ground`.
void Looks::gas(Vec ground, std::uint32_t colour, std::uint32_t colour_end, float reach, float size_end_least, float size_end_most,
                int life_least, int life_most, bool adds, float size_most, float nearest) {
    const float around = any_angle(), off = m_random.between(nearest, reach);
    Mote m;
    m.at = ground + Vec{std::cos(around) * off, std::sin(around) * off, 0.05f};
    m.art = Art::Smoke, m.flat = true;
    m.colour = colour & 0xFFFFFF, m.turns_to = true, m.colour_end = colour_end & 0xFFFFFF;
    m.opacity = static_cast<float>(colour >> 24), m.opacity_end = static_cast<float>(colour_end >> 24);
    m.life = m_random.whole(life_least, life_most);  // the same number on PAL
    m.size = m_random.between(0.0f, size_most), m.size_end = m_random.between(size_end_least, size_end_most);
    m.angle = any_angle();
    m.smoke = !adds;
    m_motes.push_back(m);
}

// particle_spawn_bubble, from a unit below a burst.
void Looks::bubble(Vec below, float wide, bool may_add) {
    if (m_bubbles.size() >= kMostBubbles) m_bubbles.erase(m_bubbles.begin());
    const float x = m_random.between(-wide, wide), y = m_random.between(-wide, wide), z = m_random.between(0.5f, 1.0f);
    Bubble b;
    b.at = below - Vec{0.0f, 0.0f, 1.0f};
    b.velocity = unit({x, y, z}) * m_random.between(0.00333333365f, 0.01f);
    b.left = m_pace.ticks(m_random.whole(70, 140));
    b.size = 5250.0f * kParticle;
    b.most = m_random.between(0.05f, 0.15f) * m_random.between(0.75f, 1.25f);
    b.top = m_hero.z + 1.0f;
    b.sway = any_angle();
    b.sway_speed = m_pace.a_tick(m_random.between(100.0f, 400.0f) * kDegree);
    b.sways = m_random.between(0.00833333377f, 0.0233333334f);
    b.adds = may_add && !one_in(3);
    m_bubbles.push_back(b);
}

// fx_ring_spawn_level. Its model is a shallow bowl this wide at scale 1.
void Looks::ring(Vec at, float least, float most, float growth) {
    Ring r;
    r.at = at, r.half = 0.231f * m_random.between(least, most), r.growth = growth, r.angle = any_angle();
    m_rings.push_back(r);
}

void Looks::spray(std::size_t level, Vec muzzle, Vec direction, Vec forward, Vec left, Vec up, const Ground& ground) {
    if (length(m_eye.at - muzzle) < kInTheEye) return;
    const bool strong = level >= 2;
    Vec way = direction;
    // Each goes a little further off the way than the last.
    const auto next = [&](float down, float rise, float aside, float slow, float fast) {
        way = turned(way, left, m_random.between(down, rise) * kDegree);
        way = turned(way, up, m_random.between(-aside, aside) * kDegree);
        way = unit(way, direction) * m_random.between(slow, fast);
    };
    if (strong) {
        for (int i = 0; i < 8; ++i) {
            Vec at, normal;
            if (ground(muzzle + unit(forward) * (12.0f * m_random.between(0.0f, 1.0f)), 5.0f, at, normal)) {
                gas(at, 0x5005B182, 0x05B182, 0.6f, 1.0f, 4.0f, 70, 130, false, 1.2f);
            }
        }
    }
    const float wide = strong ? 3.0f : 4.0f, low = strong ? -2.0f : -2.5f, slow = strong ? 0.2f : 0.1f;
    for (int i = 0; i < (strong ? 20 : 16); ++i) {
        next(low, 1.0f, wide, slow, strong ? 0.6f : 0.5f);
        sprite_mote(muzzle, way, {Art::Glob, m_random.whole(30, 50), 0x30, 63000.0f, 42000.0f, strong ? kSprayGravity : 0.000277777784f, m_random.whole(1, 4)});
    }
    for (int i = 0; i < (strong ? 16 : 12); ++i) {
        next(-0.5f, 1.0f, 1.0f, slow, strong ? 0.5f : 0.4f);
        const int life = strong ? m_random.whole(30, 50) : m_random.whole(20, 40);
        sprite_mote(muzzle, way, {Art::Smoke, life, 0x20, 84000.0f, 168000.0f, strong ? kSprayGravity : 0.0f});
    }
    for (int i = 0; i < (strong ? 12 : 8); ++i) {
        next(low, 1.0f, wide, slow, strong ? 0.6f : 0.5f);
        const int life = strong ? m_random.whole(30, 50) : m_random.whole(20, 40);
        sprite_mote(muzzle, way, {Art::Bubble, life, 0x30, 63000.0f, 21000.0f, strong ? 0.00111111114f : 0.0f});
    }
    for (int i = 0; i < (strong ? 12 : 8); ++i) {
        next(low, 1.0f, wide, slow, strong ? 0.5f : 0.4f);
        green_spark(muzzle, way, 0.0055555557f);
    }
}

void Looks::idle(Vec muzzle, bool last) {
    if (length(m_eye.at - muzzle) < kInTheEye) return;
    if (last) {
        sprite_mote(muzzle, {}, {Art::Glob, m_random.whole(10, 20), 0x30, 52500.0f, 157500.0f, 0.000138888892f, m_random.whole(1, 4)});
    } else {
        sprite_mote(muzzle, {}, {Art::Smoke, m_random.whole(10, 20), 0x30, 63000.0f, 31500.0f, 0.000555555569f, m_random.whole(1, 4)});
    }
    if (!one_in(12)) return;
    const auto off = [&] { return m_random.between(-0.075f, 0.075f); };
    const float x = off(), y = off(), z = off();
    // With none given it falls by the game's own.
    green_spark(muzzle + Vec{x, y, z}, {0.0f, 0.0f, m_random.between(0.005f, 0.015f)}, 0.0063f);
}

// ---- in flight ----

void Looks::shots(const Blobs& blobs, const Ground& ground) {
    for (const Blob& b : blobs.blobs()) {
        shadow(b, ground);
        trail(b, ground);
    }
    for (const End& e : blobs.ends()) end(e);
    for (const Burst& b : blobs.bursts()) big_burst(b);
}

void Looks::trail(const Blob& b, const Ground& ground) {
    const bool ball = b.kind == Blob::Kind::Ball, bomb = b.kind == Blob::Kind::Bomb;
    if (ball) {
        const auto off = [&] { return m_random.between(-0.1f, 0.1f); };
        const float x = off(), y = off(), z = off();
        sprite_mote(b.at + Vec{x, y, z}, {0.0f, 0.0f, m_pace.a_tick(m_random.between(0.4f, 1.0f))}, {Art::Glob, m_random.whole(10, 15), 0x4F, 58800.0f, 27300.0f, 0.0f, 1});
    }
    // Every tick for the bomb, one in three for the others.
    const int opacity = bomb ? 0x20 : 64;
    const auto puff = [&](Art art, float least, float most, float size, float size_end) {
        if (!bomb && !one_in(3)) return;
        const Vec way = any_way(least, most);
        sprite_mote(b.at + way * 10.0f, way, {art, m_random.whole(10, 30), opacity, size, size_end, 0.00666666683f});
    };
    puff(Art::Smoke, 0.035f, 0.05f, bomb ? 94500.0f : ball ? 126000.0f : 84000.0f, bomb ? 199500.0f : ball ? 231000.0f : 189000.0f);
    puff(Art::Glob, 0.01f, 0.04f, bomb ? 73500.0f : ball ? 105000.0f : 63000.0f, bomb ? 52500.0f : ball ? 84000.0f : 42000.0f);
    puff(Art::Bubble, 0.01f, 0.03f, bomb ? 73500.0f : ball ? 84000.0f : 63000.0f, bomb ? 31500.0f : ball ? 42000.0f : 21000.0f);
    if (one_in(3)) {
        green_spark(b.at + any_way(0.01f, 0.03f) * 20.0f, {0.0f, 0.0f, -m_random.between(0.01f, 0.05f)}, bomb ? 0.00277777785f : 0.00416666688f);
    }
    if (!one_in(bomb ? 2 : 3)) return;
    Vec at, normal;
    if (!ground(b.at, 5.0f, at, normal)) return;
    if (ball) {
        gas(at, 0x5005C162, 0x05C162, 0.6f, 2.0f, 5.0f, 100, 160, !one_in(3), 1.75f);
    } else {
        gas(at, 0x5005C162, 0x05C162, 0.6f, 1.0f, 5.0f, 100, 160, bomb && !one_in(3));
    }
}

// blob_shadow_add, drawn as the Nitro Launcher's.
void Looks::shadow(const Blob& b, const Ground& ground) {
    Vec at, normal;
    if (!ground(b.at + Vec{0.0f, 0.0f, 0.5f}, 40.0f, at, normal)) return;
    const float half = 0.5f * b.shadow() * std::max(0.25f, (8.0f - length(b.at - at)) / 8.0f);
    flat_square(at + Vec{0.0f, 0.0f, 0.025f}, normal, half, 0.0f, Art::Shadow, 0x38000000);
}

void Looks::flat_square(Vec at, Vec normal, float half, float angle, Art art, std::uint32_t colour) {
    const Vec up = unit(normal, {0.0f, 0.0f, 1.0f});
    const Vec flat = unit(cross(up, std::fabs(up.x) < 0.9f ? Vec{1.0f, 0.0f, 0.0f} : Vec{0.0f, 1.0f, 0.0f}));
    const Vec x = turned(flat, up, angle) * half, y = cross(up, x);
    Quad q;
    q.picture = static_cast<int>(art), q.blend = Quad::Blend::Cover, q.hides = false;
    q.corners = {{{at - x + y, colour, {0.0f, 0.0f}}, {at - x - y, colour, {0.0f, 1.0f}},
                  {at + x + y, colour, {1.0f, 0.0f}}, {at + x - y, colour, {1.0f, 1.0f}}}};
    add(q);
}

// landing_marker_draw: two squares on the ground, one turning each way.
void Looks::landing(Vec at, Vec normal) {
    const int round = m_pace.ticks(180);
    const float angle = static_cast<float>(m_ticks % round) * 2.0f * kPi / static_cast<float>(round);
    flat_square(at, normal, 1.0f, angle, Art::MarkFirst, 0x70F0F0B0);
    flat_square(at, normal, 1.0f, -angle, Art::MarkSecond, 0x50F0F0B0);
}

// ---- where they burst ----

void Looks::end(const End& e) {
    for (int i = 0; i < (e.kind == Blob::Kind::Bomb ? 1 : 2); ++i) gas(e.at, 0x30305020, 0x182810, 0.6f, 1.5f, 5.5f, 100, 160, false);
    if (e.kind == Blob::Kind::Bomb) return;
    ring(e.at, 2.0f, 2.5f, 1.04f);
    bubble(e.at, 1.0f, false);
    if (one_in(3)) green_spark(e.at, any_way(0.01f, 0.03f) * 4.0f, 0.00833333377f);
    gas(e.at, 0x5005D152, 0x05D152, 2.5f, 3.0f, 5.0f, 100, 160, e.kind == Blob::Kind::Ball && !one_in(3));
}

void Looks::big_burst(const Burst& b) {
    if (b.fresh) {
        const float heading = std::atan2(m_eye.at.y - b.at.y, m_eye.at.x - b.at.x);
        for (int i = 0; i < 40; ++i) {
            const auto off = [&] { return m_random.either_way(0.0f, 0.1f); };
            const float x = off(), y = off(), z = off(), size = m_random.between(0.7f, 1.4f);
            const float fast = m_pace.a_tick(m_random.between(7.0f, 10.0f)), turn = heading + m_random.either_way(0.0f, 80.0f * kDegree);
            Sprite s{i < 20 ? Art::Glob : Art::Bubble, m_random.whole(30, 50), 0x30, size / kParticle, size * (i < 20 ? 0.1f : 0.05f) / kParticle, 0.00444444455f};
            s.opacity_end = 0x30, s.colour = 0x06C182;
            s.spin = static_cast<int>(m_random.either_way(2.0f, 5.0f));
            sprite_mote(b.at + Vec{x, y, z}, {std::cos(turn) * fast, std::sin(turn) * fast, m_pace.a_tick(m_random.between(0.0f, 12.0f))}, s);
            m_motes.back().smoke = false;
        }
        for (int i = 0; i < 5; ++i) gas(b.at, 0x5005D152, 0x05D152, 2.75f, 3.0f, 5.0f, 100, 160, !one_in(3), 1.5f, 0.5f);
        return;
    }
    // From here on its last ticks: it starts with kBurstTicks.
    if (b.left == m_pace.ticks(69) || b.left == m_pace.ticks(65) || b.left == m_pace.ticks(60)) ring(b.at, 3.5f, 4.5f, 1.05f);
    for (int i = 0; i < 2; ++i) bubble(b.at, 1.1f, true);
    gas(b.at, 0x5005D152, 0x05D152, 2.5f, 3.0f, 5.0f, 100, 160, !one_in(3));
}

// ---- the infected ----

void Looks::infected(const EnemyBody& body) {
    const auto puff = [&](Vec at, Vec velocity, int longest, float size, float growth) {
        const int kind = m_random.whole(0, 3);
        Mote m;
        m.at = at, m.velocity = velocity;
        m.art = kind == 0 ? Art::Smoke : kind == 1 ? Art::Glob : Art::Bubble;
        m.colour = 0x05A182, m.opacity = 48.0f;
        m.life = m_pace.ticks(m_random.whole(10, longest));
        // particle_smoke_puff_update.
        m.size = size * 1000.0f * kParticle, m.size_end = (size + growth) * 1000.0f * kParticle;
        m.angle = any_angle();
        m.smoke = true;
        m_motes.push_back(m);
    };
    for (const Limb& limb : body.limbs) {
        if (m_random.coin()) continue;
        if (limb.ball) {
            puff(limb.from + any_way(0.0f, limb.radius), {}, 18, 75.0f, 120.0f);
        } else {
            const float most = limb.radius * 0.4f, part = m_random.between(0.0f, 1.0f);
            const float x = m_random.between(-most, most), y = m_random.between(-most, most), z = m_random.between(-most, most);
            puff(limb.from + (limb.to - limb.from) * part + Vec{x, y, z}, {}, 18, 75.0f, 120.0f);
        }
    }
    if (!body.limbs.empty() || body.points.empty()) return;
    for (int i = 0; i < 10; ++i) {
        const auto at = static_cast<std::size_t>(m_random.whole(0, static_cast<int>(body.points.size()) - 1));
        puff(body.points[std::min(at, body.points.size() - 1)], {0.0f, 0.0f, m_random.between(-0.05f, 0.05f)}, 25, 45.0f, 90.0f);
    }
}

void Looks::finish() {
    for (const Ring& r : m_rings) flat_square(r.at + Vec{0.0f, 0.0f, 0.1f}, {0.0f, 0.0f, 1.0f}, r.half, r.angle, Art::Ring, with_strength(0x05D152, 128 - r.age * 5));
    const Vec right = unit(cross(m_eye.forward, m_eye.up), {0.0f, 1.0f, 0.0f});
    for (const Bubble& b : m_bubbles) {
        const int strength = b.left < 14 ? 0x88 * b.left / 14 : 0x88;
        sprite(b.at + right * (std::sin(b.sway) * b.sways), Art::Bubble, with_strength(0x10D162, strength), b.size * kMoteHalf, 0.0f, 0.0f);
        if (!b.adds && !m_quads.empty()) m_quads.back().blend = Quad::Blend::Cover;
    }
    motes();
}

}  // namespace rac3::infector
