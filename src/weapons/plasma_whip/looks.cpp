// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/plasma_whip/looks.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace rac3::plasma_whip {

namespace {
constexpr float kDegree = 0.017453292f;
constexpr std::size_t kMostScorches = 25;
constexpr int kEmbers = 30, kFewEmbers = 6;  // of the first piece that touches something in a tick, and of the others
constexpr std::uint32_t kViolet = 0x7C0030;
constexpr Vec kUp = {0.0f, 0.0f, 1.0f};
}  // namespace

void Looks::clear() {
    clear_art();
    m_scorches.clear();
    m_rings.clear();
}

void Looks::start(const Eye& eye) {
    begin(eye);
    m_scroll = std::fmod(m_scroll + 0.1f, 4.0f);
    for (Ring& r : m_rings) ++r.age, r.half *= 1.04f;
    m_rings.erase(std::remove_if(m_rings.begin(), m_rings.end(), [](const Ring& r) { return r.age * 5 >= 128; }), m_rings.end());
    // whip_scorch_update, with game_spring.
    for (Scorch& s : m_scorches) {
        for (Scorch::Flame& f : s.flames) f.scroll = std::fmod(f.scroll + f.speed, 8.0f);
        if (s.phase == 1) {
            if (--s.left <= 0) s.phase = 2;
            continue;
        }
        const float to = s.phase == 0 ? 0.5f : 0.0f;
        s.change = std::clamp(s.change + std::clamp((to - s.strength) * 0.002f, -0.0002f, 0.0002f) * 6.0f, -0.02f, 0.02f);
        s.strength = s.phase == 0 ? std::min(s.strength + s.change, 0.5f) : std::max(s.strength + s.change, 0.0f);
        if (std::fabs(s.strength - to) > 0.01f) continue;
        s.strength = to, s.change = 0.0f;
        s.phase = s.phase == 0 ? 1 : 3, s.left = m_pace.ticks(60);
    }
    m_scorches.erase(std::remove_if(m_scorches.begin(), m_scorches.end(), [](const Scorch& s) { return s.phase == 3; }), m_scorches.end());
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
    m.opacity = s.opacity, m.opacity_end = s.opacity_end;
    m.size = s.size, m.size_end = s.size_end;
    m.angle = any_angle(), m.spin = s.spin * kSpin;
    m.gravity = m_pace.gravity(s.gravity);
    m.smoke = s.covers;
    m_motes.push_back(m);
}

void Looks::flat(Vec at, Vec normal, float half, float angle, Art art, std::uint32_t colour) {
    const Vec up = unit(normal, kUp);
    const Vec side = unit(cross(up, std::fabs(up.x) < 0.9f ? Vec{1.0f, 0.0f, 0.0f} : Vec{0.0f, 1.0f, 0.0f}));
    const Vec x = turned(side, up, angle) * half, y = cross(up, x);
    Quad q;
    q.picture = static_cast<int>(art), q.hides = false;
    q.corners = {{{at - x + y, colour, {0.0f, 0.0f}}, {at - x - y, colour, {0.0f, 1.0f}},
                  {at + x + y, colour, {1.0f, 0.0f}}, {at + x - y, colour, {1.0f, 1.0f}}}};
    add(q);
}

// ---- the whip ----

void Looks::strand(const std::vector<Vec>& points, std::uint32_t core, std::uint32_t glow, float half, float wider) {
    constexpr int kStrength = 0x4F;
    for (std::size_t i = 0; i + 1 < points.size(); ++i) {
        const bool last = i + 2 == points.size();
        const std::uint32_t core_from = with_strength(core, kStrength), glow_from = with_strength(glow, kStrength / 3);
        const std::uint32_t core_to = last ? 0u : core_from, glow_to = last ? 0u : glow_from;
        ribbon({points[i], half, core_from, 0.0f}, {points[i + 1], half, core_to, 1.0f}, Art::Strand, Quad::Blend::Add);
        ribbon({points[i], half * wider, glow_from, 0.0f}, {points[i + 1], half * wider, glow_to, 0.33f}, Art::Strand, Quad::Blend::Add);
    }
}

void Looks::rope(const Rope& rope, std::size_t level) {
    const bool last = level + 1 == kLevels;
    const float wide = !last ? 0.12f : rope.busy() ? 0.09f : 0.06f;
    const std::uint32_t outer = last ? 0x7F000000 : level < 2 ? 0x5F204080 : 0x5F804020;
    const std::uint32_t inner = last ? 0x7F000000 : level < 2 ? 0x5F202080 : 0x5F804020;
    const Quad::Blend blend = last ? Quad::Blend::Cover : Quad::Blend::Add;
    std::vector<Vec> points = {rope.start()};
    for (std::size_t i = 0; i < kLinks; ++i) {
        const Vec from = rope.joint_before(i), to = rope.links()[i].point;
        ribbon({from, wide, outer, -m_scroll}, {to, wide, outer, 1.0f - m_scroll}, Art::Rope, blend);
        ribbon({from, wide * 0.5f, inner, -m_scroll}, {to, wide * 0.5f, inner, 1.0f - m_scroll}, Art::Rope, blend);
        if (i + 1 < kLinks) points.push_back(rope.links()[i].at);
    }
    const float half = rope.busy() ? m_random.between(0.01f, 0.03f) : m_random.between(0.03f, 0.05f), wider = m_random.between(3.0f, 5.0f);
    strand(points, last ? 0xFF0000 : 0x7F7F7F, last ? 0xFF1010 : level < 2 ? 0x2020FF : 0xFF8040, half, wider);
    if (level < 3) return;
    const float off = rope.busy() ? 0.15f : 0.12f;
    for (Vec& p : points) {
        const float x = m_random.between(-off, off), y = m_random.between(-off, off), z = m_random.between(-off, off);
        p = p + Vec{x, y, z};
    }
    strand(points, 0x7F7F7F, last ? 0xFF2020 : 0x2020FF, 0.032f, 1.2f);
}

void Looks::rope_particles(const Rope& rope, std::size_t level) {
    const bool last = level + 1 == kLevels, early = level < 2;
    const Art art = early ? Art::Fire : Art::Frost;
    const auto& links = rope.links();
    for (std::size_t i = 1; i < kLinks; ++i) {
        const auto somewhere = [&] { return links[i - 1].at + (links[i].at - links[i - 1].at) * m_random.between(0.0f, 1.0f); };
        const auto colour = [&] { return early ? 0x404000u | static_cast<std::uint32_t>(m_random.whole(0x40, 0x64)) : 0xC8C8C8u; };
        // A black one and a violet one around it, which cover what is behind.
        const auto dark = [&](int life, float least, float most, float end, float violet, float violet_end, float fades) {
            sprite_mote(somewhere(), {}, {Art::Dark, 0x000000, life, 127.0f, 127.0f, m_random.between(least, most), end, m_random.either_way(2.0f, 3.0f), 0.0f, true});
            sprite_mote(somewhere(), {}, {Art::Dark, kViolet, life, 48.0f, fades, m_random.between(least, most) * violet, violet_end, m_random.either_way(2.0f, 3.0f), 0.0f, true});
        };
        if (rope.busy()) {
            for (int n = 0; n < 8; ++n) {
                const int life = m_random.whole(2, 3);
                if (last) {
                    dark(life, 0.4f, 0.7f, 0.03f, 1.3f, 0.06f, 48.0f);
                } else {
                    sprite_mote(somewhere(), {}, {art, colour(), life, 79.0f, 0.0f, early ? 0.2f : 0.25f, early ? 0.3f : 0.35f, 1.0f, 0.0f, !early && one_in(4)});
                }
            }
        } else {
            for (int n = 0; n < 2; ++n) {
                const int life = m_random.whole(6, 12);
                if (last) {
                    const Art wisp = static_cast<Art>(static_cast<int>(Art::Wisp1) + m_random.whole(0, 3));
                    sprite_mote(somewhere(), {}, {wisp, 0x804020, life, 63.0f, 0.0f, 0.11f, 0.2f});
                } else {
                    sprite_mote(somewhere(), {}, {art, colour(), life, 63.0f, 0.0f, 0.1f, 0.22f, 1.0f, 0.0f, !early && one_in(4)});
                }
            }
            if (last) dark(8, 0.25f, 0.35f, 0.01f, 1.1f, 0.02f, 0.0f);
        }
        const Vec rises = kUp * m_random.between(0.0025f, 0.01f);
        if (!last) {
            // particle_spawn_smoke, whose opacity comes in ten ticks and goes in twenty.
            const float size = m_random.between(0.1f, 0.2f);
            const std::uint32_t grey = early ? 0x404000u | static_cast<std::uint32_t>(m_random.whole(0x46, 0x96)) : 0x606060u;
            sprite_mote(somewhere(), rises, {early ? Art::Smoke : art, grey, 30, 96.0f, 0.0f, size, size * 0.8f, m_random.either_way(1.0f, 5.0f), 0.0f, one_in(3)});
        }
        if (early) {
            if (one_in(100)) sprite_mote(somewhere(), rises, {Art::Spark, 0xFFFFFF, 80, 77.0f, 77.0f, m_random.between(0.024f, 0.14f), 0.0f, 0.0f});
        } else if (one_in(200)) {
            const auto blue = static_cast<std::uint32_t>(m_random.whole(0x40, 0x64)) << 16 | 0x4040u;
            const float size = m_random.between(0.1f, 0.2f);
            sprite_mote(somewhere(), rises, {Art::Spark, blue, m_random.whole(120, 240), 100.0f, 0.0f, size, size, 0.0f});
            m_motes.back().turns_to = true, m_motes.back().colour_end = 0xFF4646;
        }
    }
}

void Looks::touch(const Touch& t, std::size_t level, int embers) {
    for (int i = 0; i < embers; ++i) {
        const auto off = [&] { return m_random.either_way(0.0f, 0.3f); };
        const float x = off(), y = off(), z = off();
        const Vec at = t.from + (t.to - t.from) * m_random.between(0.0f, 1.0f), to_eye = m_eye.at - at;
        const float turn = std::atan2(to_eye.y, to_eye.x) + m_random.either_way(0.0f, 80.0f * kDegree), rise = m_random.between(0.0f, 80.0f * kDegree);
        const float fast = m_pace.a_tick(m_random.between(0.1f, 3.5f)), size = m_random.between(0.01f, 0.1f);
        const int life = m_random.whole(7, 15);
        const Vec way = Vec{std::cos(turn) * std::cos(rise), std::sin(turn) * std::cos(rise), std::sin(rise)} * fast;
        sprite_mote(at + Vec{x, y, z}, way, {level < 2 ? Art::Fire : Art::Frost, 0x7F7F7F, life, 127.0f, 0.0f, size, size + 500.0f / 210000.0f * static_cast<float>(life), m_random.either_way(1.0f, 2.0f)});
    }
    if (t.enemy || m_scorches.size() >= kMostScorches) return;
    Scorch s;
    s.normal = t.normal, s.strong = level >= 2;
    for (Scorch::Flame& f : s.flames) {
        const float x = m_random.between(-0.1f, 0.1f), y = m_random.between(-0.1f, 0.1f);
        f.at = t.at + Vec{x, y, 0.0f};
        f.speed = m_random.between(-0.03f, -0.01f), f.scroll = m_random.between(-7.99f, 0.0f);
        f.wide = m_random.between(0.3f, 0.5f), f.high = m_random.between(0.2f, 1.3f);
        f.flipped = m_random.coin();
    }
    m_scorches.push_back(s);
}

// whip_scorch_draw: a glow on the surface with a white spot in it, and two flames that stand on it and face the eye.
void Looks::scorches() {
    for (const Scorch& s : m_scorches) {
        const std::uint32_t colour = s.strong ? 0x803010 : 0x103080;
        const int strength = s.phase == 2 ? static_cast<int>(s.strength * 128.0f) : 0x40;
        const Vec at = s.flames[0].at + s.normal * 0.02f;
        flat(at, s.normal, 0.35f, 0.0f, Art::Mark, with_strength(colour, strength));
        flat(at, s.normal, 0.075f, 0.0f, Art::Mark, with_strength(0xFFFFFF, strength));
        const float size = s.phase == 2 ? 0.5f : s.strength;
        for (int i = 0; i < 2; ++i) {
            const Scorch::Flame& f = s.flames[i];
            const Vec right = unit(cross(unit(m_eye.at - f.at), kUp), {0.0f, 1.0f, 0.0f}) * (f.wide * size), up = kUp * (f.high * size);
            const std::uint32_t low = with_strength(colour, strength), high = with_strength(colour, 0);
            const float u = f.scroll, v = f.flipped ? 0.0f : 1.0f;
            Quad q;
            q.picture = static_cast<int>(Art::Flame), q.hides = false;
            q.blend = i == 0 ? Quad::Blend::Cover : Quad::Blend::Add;
            q.corners = {{{f.at - right, low, {u, v}}, {f.at - right * 0.4f + up, high, {u + 1.0f, v}},
                          {f.at + right, low, {u, 1.0f - v}}, {f.at + right * 0.4f + up, high, {u + 1.0f, 1.0f - v}}}};
            add(q);
        }
    }
}

void Looks::whip(const Whip& whip, std::size_t level, bool seen) {
    int embers = kEmbers;
    for (const Touch& t : whip.touches()) touch(t, level, std::exchange(embers, kFewEmbers));
    if (!seen || !whip.rope().out()) return;
    rope(whip.rope(), level);
    rope_particles(whip.rope(), level);
}

// ---- its waves ----

void Looks::eruptions(const std::vector<Eruption>& all, Blasts& blasts) {
    for (const Eruption& e : all) {
        Blast b;
        b.at = e.at;
        b.scale = 0.5f;
        b.sparks = b.sparks2 = b.sparks3 = 2, b.smoke = 5, b.glares = 2;
        b.colours = {0xFF2E10, 0xFF8020, 0xFF7F40, 0xFF3020, 0xFF8F5F, 0xFF8020, 0x7FFF3030, 0x28FF8020, 0xFF8040};
        blasts.add(b, m_eye.at);
        if (e.last) {
            for (int i = 0; i < 4; ++i) {
                const Vec way = any_way(0.025f, 0.0666667f);
                const Vec up = {way.x, way.y, std::fabs(way.z) + m_random.between(1.0f, 3.0f) / 60.0f};
                const Vec velocity = m_pace.pal ? up * 1.2f : up;
                sprite_mote(e.at, velocity, {Art::Dark, 0x000000, 60, 127.0f, 127.0f, m_random.between(0.8f, 1.25f), 0.01f, m_random.either_way(2.0f, 3.0f), 0.00433333358f, true});
                sprite_mote(e.at, velocity, {Art::Dark, kViolet, 60, 48.0f, 48.0f, m_random.between(0.8f, 1.25f) * 1.25f, 0.02f, m_random.either_way(2.0f, 3.0f), 0.00433333358f, true});
            }
        }
        for (int i = 0; i < 2; ++i) {
            const Vec way = e.last ? any_way(1.0f, 2.5f) : any_way(1.0f, 4.5f);
            const float rise = e.last ? m_random.between(7.0f, 10.5f) : m_random.between(5.0f, 8.0f);
            const float size = m_random.between(0.06f, 0.22f);
            const std::uint32_t colour = one_in(3) ? 0x273538 : 0x263438;
            sprite_mote(e.at, Vec{m_pace.a_tick(way.x), m_pace.a_tick(way.y), m_pace.a_tick(std::fabs(way.z) + rise)},
                        {Art::Rock, colour, m_random.whole(90, 150), 127.0f, 127.0f, size, size, -2.0f, 0.00433333358f, true});
        }
        // fx_ring_spawn_level, as the Infector's.
        m_rings.push_back({e.at + kUp * 0.1f, 0.231f * m_random.between(3.5f, 4.5f), any_angle(), e.last ? 0xFF1040u : 0xFF1010u, 0});
    }
}

void Looks::cuts(const std::vector<CuttingWave>& all) {
    for (const CuttingWave& w : all) {
        const auto points = w.points();
        if (w.left < m_pace.ticks(30)) {
            for (std::size_t i = 0; i + 1 < points.size(); ++i) {
                const Vec at = points[i] + (points[i + 1] - points[i]) * m_random.between(0.0f, 1.0f);
                const auto off = [&] { return m_random.between(-2.0f, 2.0f); };
                const float x = off(), y = off(), z = off();
                const Vec way = w.step * -0.0333333f + Vec{m_pace.a_tick(x), m_pace.a_tick(y), m_pace.a_tick(z - 1.0f)};
                const int life = m_random.whole(3, 6);
                sprite_mote(at, way, {Art::Dark, 0x000000, life, 127.0f, 127.0f, m_random.between(0.4f, 0.8f), 0.1f, m_random.either_way(2.0f, 3.0f), 0.0f, true});
                sprite_mote(at, way, {Art::Dark, kViolet, life, 48.0f, 48.0f, m_random.between(0.4f, 0.8f) * 1.35f, 0.1f, m_random.either_way(2.0f, 3.0f), 0.0f, true});
            }
        }
        // fx_trail, from where it is over where it was.
        std::vector<Vec> places = {w.at};
        for (const Vec& p : w.trail) {
            if (length(p - places.back()) > 0.01f) places.push_back(p);
        }
        for (std::size_t i = 0; i + 1 < places.size(); ++i) {
            const auto colour = [&](std::size_t at) { return between_colours(0x7FFF1030, 0x00FF0020, static_cast<float>(at) / static_cast<float>(places.size() - 1)); };
            const Vec side = w.along * kWaveHalf;
            Quad q;
            q.picture = static_cast<int>(Art::Trail), q.hides = false;
            q.corners = {{{places[i] + side, colour(i), {0.0f, 0.0f}}, {places[i] - side, colour(i), {0.0f, 1.0f}},
                          {places[i + 1] + side, colour(i + 1), {1.0f, 0.0f}}, {places[i + 1] - side, colour(i + 1), {1.0f, 1.0f}}}};
            add(q);
        }
        const float half = m_random.between(0.03f, 0.05f), wider = m_random.between(3.0f, 5.0f);
        for (const Vec& tip : {points.back(), points.front()}) {
            std::vector<Vec> line;
            for (int i = 0; i < 4; ++i) {
                const auto off = [&] { return m_random.between(-0.175f, 0.175f); };
                const float x = off(), y = off(), z = off();
                line.push_back(points[3] + (tip - points[3]) * (static_cast<float>(i) * 0.25f) + Vec{x, y, z});
            }
            strand(line, 0x7F7F7F, 0xFF8040, half, wider);
        }
    }
}

void Looks::finish() {
    scorches();
    for (const Ring& r : m_rings) flat(r.at, kUp, r.half, r.angle, Art::Ring, with_strength(r.colour, 128 - r.age * 5));
    motes();
}

}  // namespace rac3::plasma_whip
