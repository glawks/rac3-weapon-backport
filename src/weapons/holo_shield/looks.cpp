// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/holo_shield/looks.hpp"

#include <algorithm>
#include <cmath>

namespace rac3::holo_shield {

namespace {
constexpr float kDegree = 0.017453292f;
constexpr Vec kUp = {0.0f, 0.0f, 1.0f};

// The layers near the eye fade (holo_shield_fade_a_start and the next three), by the distance squared.
float nearness(float distance, float from, float to) { return std::clamp((distance * distance - from) / (to - from), 0.0f, 1.0f); }

std::uint32_t faded(std::uint32_t colour, float by) {
    if (by >= 1.0f) return colour;
    return with_strength(colour, std::min(127, static_cast<int>(static_cast<float>(colour >> 24) * by)));
}
// A folding shield's: so much less each tick. RAC3 lets it run past nothing, where it starts from full again.
std::uint32_t folding(std::uint32_t colour, int from, int less) {
    return (colour & 0xFFFFFF) | (static_cast<std::uint32_t>(from - less) & 0xFF) << 24;
}
}  // namespace

void Looks::clear() {
    clear_art();
    m_turns.clear();
}

void Looks::start(const Eye& eye) {
    begin(eye);
    ++m_ticks;
}

float Looks::body(const Shield& s) {
    return static_cast<float>(s.state == Shield::State::Folds ? std::max(0, 0x15 - s.age) : 0x14) / 128.0f;
}

// It pulses in its last seconds.
Vec Looks::body_colour(const Shield& s) {
    if (s.alarm == 0.0f) return {1.0f, 1.0f, 1.0f};
    const float t = std::sin(s.alarm) * 0.5f + 0.5f;
    return Vec{128.0f, 128.0f + (48.0f - 128.0f) * t, 128.0f + (16.0f - 128.0f) * t} * (1.0f / 128.0f);
}

Looks::Turns& Looks::turns(const Shield& s) {
    for (Turns& t : m_turns) {
        if (t.id == s.id) return t.here = true, t;
    }
    m_turns.push_back({});
    m_turns.back().id = s.id, m_turns.back().flight = m_random.between(-kPi, kPi);
    return m_turns.back();
}

Looks::Mote& Looks::mote(Vec at, Vec velocity, Art art, std::uint32_t colour, int life, float opacity, float opacity_end, float size, float size_end) {
    Mote m;
    m.at = at, m.velocity = velocity, m.art = art, m.colour = colour;
    m.life = std::max(1, m_pace.ticks(life));
    m.opacity = opacity, m.opacity_end = opacity_end, m.size = size, m.size_end = size_end;
    m.angle = m_random.between(-kPi, kPi);
    m_motes.push_back(m);
    return m_motes.back();
}

// `speed` is for a second.
Vec Looks::flat_way(float speed) {
    const float a = m_random.between(-kPi, kPi), step = m_pace.a_tick(speed);
    return {std::cos(a) * step, std::sin(a) * step, 0.0f};
}

// holo_quad: a square in the shield's own plane, as its axes stretch it.
void Looks::quad(const Shield& s, Art art, std::uint32_t colour, float half, float push, float roll, Quad::Blend blend) {
    const float c = std::cos(roll), n = std::sin(roll);
    const Vec middle = s.at + s.x * push, y = s.y * (s.width * half), z = s.z * (s.height * half);
    const auto corner = [&](float a, float b, float u, float v) { return Quad::Corner{middle + y * (a * c - b * n) + z * (a * n + b * c), colour, {u, v}}; };
    Quad q;
    q.picture = static_cast<int>(art), q.blend = blend, q.hides = false;
    q.corners = {corner(-1, 1, 0, 0), corner(-1, -1, 0, 1), corner(1, 1, 1, 0), corner(1, -1, 1, 1)};
    add(q);
}

// holo_masked_strip, with the two nearest of its pictures.
void Looks::strip(const Shield& s, const WallKind& kind, std::uint32_t colour, float roll, float turn, float push) {
    const auto turns = static_cast<float>(kind.turns);
    float place = turn / (2.0f * kPi) * turns;
    place -= std::floor(place / turns) * turns;
    const float whole = std::floor(place), part = place - whole;
    const std::size_t first = static_cast<std::size_t>(whole) % kind.turns, next = (first + 1) % kind.turns;
    const auto strength = static_cast<float>(colour >> 24);
    const auto art = [&](std::size_t i) { return static_cast<Art>(kFirstWall + kind.first + i); };
    quad(s, art(first), with_strength(colour, strength * (1.0f - part)), 1.0f, push, roll);
    quad(s, art(next), with_strength(colour, strength * part), 1.0f, push, roll);
}

void Looks::shields(const Shields& all, std::size_t level, Vec hero, Blasts& blasts) {
    for (Turns& t : m_turns) t.here = false;
    for (const Shield& s : all.all()) {
        Turns& t = turns(s);
        if (s.state == Shield::State::Flies) {
            flying(s, t);
        } else if (s.state != Shield::State::Lands) {
            wall(s, t, level);
            sparks(s);
            if (s.whole() && level > 0) charge(s, level);
            links(s, level, hero);
        }
    }
    m_turns.erase(std::remove_if(m_turns.begin(), m_turns.end(), [](const Turns& t) { return !t.here; }), m_turns.end());
    for (const Pulse& p : all.pulses()) pulse(p);
    // holo_pulse_hit_burst.
    for (const Burst& e : all.bursts()) {
        Blast b;
        b.at = e.at;
        b.sparks2 = b.smoke = b.glares = 5, b.scale = 0.4f;
        b.colours = {0xF78E38, 0xF76300, 0xFF7F40, 0xFF2000, 0xFF8F00, 0xFF6430, 0x7FFFA060, 0x28FF0000, 0xFF6430};
        blasts.add(b, m_eye.at);
    }
}

// holo_shield_flight_draw and holo_unfold_sparks.
void Looks::flying(const Shield& s, Turns& t) {
    t.flight = std::remainder(t.flight + kDegree, 2.0f * kPi);
    const auto glow = [&](Art art, std::uint32_t colour, float half, float angle) { sprite(s.at, art, colour, half, 0.08f, angle); };
    glow(Art::Fire, 0x40505050, 0.5f, t.flight * 2.5f);
    glow(Art::Rays, 0x207F2040, 0.5f, t.flight * -1.5f);
    glow(Art::Heart, 0x207F2040, 0.5f, t.flight);
    glow(Art::Star, 0x20FF7F00, 0.36f, t.flight * 0.5f);
    glow(Art::Jag, 0x507F7F7F, 0.11f, m_random.between(-kPi, kPi));

    const int steps = std::min(20, static_cast<int>(length(s.at - s.before) / 0.1f));
    for (int i = 0; i < steps; ++i) {
        const Vec at = s.before + (s.at - s.before) * (static_cast<float>(i) / static_cast<float>(steps));
        const bool adds = m_random.coin();
        const int life = m_random.whole(3, 6);
        Mote& m = mote(at, {0.0f, 0.0f, m_pace.a_tick(m_random.between(0.1f, 0.2f))}, Art::Twinkle, adds ? 0xFF7F40 : 0xFF4040, life,
                       adds ? 64.0f : 96.0f, 0.0f, 0.3f, 0.3f + static_cast<float>(life) / 21.0f);
        m.smoke = !adds;
        m.spin = m_random.either_way(1.0f, 3.0f) * kSpin;
    }
}

void Looks::sparks(const Shield& s) {
    const auto jitter = [&] { return m_random.between(-0.15f, 0.15f); };
    const auto twinkle = [&](Vec from, float speed, float opacity) -> Mote& {
        Mote& m = mote(from + Vec{jitter(), jitter(), 0.0f}, flat_way(speed), Art::Twinkle, 0x804020, m_random.whole(10, 30), opacity, 0.0f, 1.0f, 0.4f);
        m.spin = -2.0f * kSpin;
        return m;
    };
    if (s.state == Shield::State::Unfolds) {
        for (int i = 0; i < 4; ++i) {
            Mote& m = twinkle(s.at, 3.0f, 127.0f);
            m.gravity = m_pace.gravity(0.00166666671f);
            m.smoke = m_random.whole(0, 7) == 0;
        }
        if (m_random.coin()) {
            const auto off = [&] { return m_random.between(-0.1f, 0.1f) * (m_pace.pal ? 1.2f : 1.0f); };
            Mote& m = mote(s.at, Vec{off(), off(), off() + m_pace.a_tick(3.0f)}, Art::Spark, m_random.coin() ? 0x407FFF : 0x80DFFF,
                           m_random.whole(10, 20), 127.0f, 0.0f, 0.45f, 0.45f);
            m.turns_to = true, m.colour_end = 0x0000FF;
            m.gravity = m_pace.gravity(0.00166666671f);
        }
    } else if (s.state == Shield::State::Stands) {
        for (int i = 0; i < 2; ++i) twinkle(s.foot, 5.0f, 95.0f);
    }
}

// From its rim to its middle: one at V2, and from V3 on as many as it has taken hits.
void Looks::charge(const Shield& s, std::size_t level) {
    const int many = level == 1 ? 1 : std::min(s.charge, 4);
    for (int i = 0; i < many; ++i) {
        const int point = m_random.whole(0, 11);
        const Vec a = s.rim(point), b = s.rim(point + 1), at = a + (b - a) * m_random.between(0.0f, 1.0f);
        Mote& m = mote(at, unit(s.at - at) * m_pace.a_tick(m_random.between(1.5f, 2.0f)), Art::Spark, level == 1 ? 0x804020 : 0x204080,
                       m_random.whole(20, 25), 0.0f, 127.0f, 0.11f, m_random.between(0.04f, 0.06f));
        m.spin = m_random.either_way(2.0f, 5.0f) * kSpin;
    }
}

void Looks::wall(const Shield& s, Turns& t, std::size_t level) {
    const bool old = level < 2;
    const auto turn = [&](float& angle, float from, float to) { angle = std::remainder(angle + m_random.between(from, to) * kDegree, 2.0f * kPi); };
    turn(t.wall1, -1.0f, -0.5f), turn(t.flat1, -2.0f, -1.0f);
    turn(t.wall2, -1.5f, -1.0f), turn(t.wall3, -1.5f, -0.5f);
    if (old) {
        turn(t.flat2, 1.5f, 2.5f), turn(t.flat3, 0.5f, 1.5f);
    } else {
        turn(t.flat2, -2.5f, -1.5f), turn(t.flat3, -1.5f, -0.5f);
    }
    if (s.state != Shield::State::Struck) t.hit_ring = 0.0f;
    const Vec off = s.at - m_eye.at;
    const float distance = std::hypot(off.x, off.y);
    const float near_a = nearness(distance, 13.0f, 25.0f), near_b = nearness(distance, 13.0f, 38.0f);
    if (old) {
        old_wall(s, t, near_a, near_b);
    } else {
        new_wall(s, t, level, near_a, near_b);
    }
}

// holo_wall_draw_v1, holo_hit_draw_v1 and holo_fold_draw_v1.
void Looks::old_wall(const Shield& s, const Turns& t, float near_a, float near_b) {
    const bool hit = s.state == Shield::State::Struck, folds = s.state == Shield::State::Folds;
    const auto tone = [&](std::uint32_t colour, float by) { return folds ? folding(colour, static_cast<int>(colour >> 24), s.age * 2) : faded(colour, by); };
    strip(s, kOldWall, tone(hit ? 0x8F800032 : 0x8FFF0032, 1.0f), t.wall1, t.flat1, 0.0f);
    if (near_a > 0.0f || hit) {
        const std::uint32_t ring = hit ? 0x2F2040FF : tone(0x2F804020, near_a);
        quad(s, Art::Ring, ring, 1.15f, 0.0f, t.flat1);
        quad(s, Art::Ring, ring, 1.15f, 0.0f, t.flat2);
    }
    if (near_b > 0.0f) {
        quad(s, Art::Hoop, tone(hit ? 0x7F320080 : 0x7FFF0032, near_b), 0.5f, 0.0f, -t.flat2);
        quad(s, Art::Hoop, tone(hit ? 0x7F050530 : 0x7F300505, near_b), 0.2f, 0.0f, t.flat2);
    }
    if (near_a > 0.0f) {
        strip(s, kOldWall, tone(hit ? 0x8F204080 : 0x8F804020, near_a), t.wall2, t.flat2, 0.05f);
        strip(s, kOldWall, tone(hit ? 0x8F7F2020 : 0x8F20207F, near_a), t.wall3, t.flat3, 0.1f);
    }
    if (near_b > 0.0f) quad(s, Art::Swirl, tone(0x7F204080, near_b), 0.6f, 0.0f, t.flat1, Quad::Blend::Cover);
}

// holo_wall_draw_v3, holo_hit_draw_v3 and holo_fold_draw_v3.
void Looks::new_wall(const Shield& s, Turns& t, std::size_t level, float near_a, float near_b) {
    const bool hit = s.state == Shield::State::Struck, folds = s.state == Shield::State::Folds;
    // Some layers start to fold from another strength than they stand with.
    const auto tone = [&](std::uint32_t colour, float by, int from = -1) {
        return folds ? folding(colour, from >= 0 ? from : static_cast<int>(colour >> 24), s.age * 2) : faded(colour, by);
    };
    if (near_b > 0.25f) {
        const float half = folds ? 0.1875f : 0.2f;
        sprite(s.at, Art::Fire, tone(0x4FFF4020, near_b), half, 0.0f, t.flat1);
        sprite(s.at, Art::Fire, tone(0x4FFF4020, near_b), half, 0.0f, -t.flat3);
        quad(s, Art::Glow, tone(0x3FFF2040, near_b), 0.225f, 0.01f, t.flat2);
        quad(s, Art::Glow, tone(0x157F1010, near_b), 1.0f, 0.01f, t.flat2);
    }
    if (near_b > 0.0f) {
        quad(s, Art::Ring, tone(0x4F204080, near_b), 1.15f, 0.0f, t.flat1);
        quad(s, Art::Ring, tone(0x4F204080, near_b), 1.15f, 0.0f, t.flat2);
        if (!hit) quad(s, Art::Edge, tone(0x1FFF1010, near_b, 0x3F), 1.1f, 0.01f, t.flat2);
    }
    if (level >= 4) quad(s, Art::Disc, folds ? folding(0x204080, 0x4F, s.age * 3) : 0x5F204080, 1.15f, 0.0f, t.flat2);
    if (hit) {
        if (t.hit_ring < 1.1f) {
            t.hit_ring += m_pace.a_tick(3.0f);
            quad(s, Art::Edge, 0x25204080, t.hit_ring, 0.01f, t.flat2);
        }
        quad(s, Art::Edge, 0x4F204080, 1.1f, 0.01f, t.flat2);
    }
    strip(s, kNewWall, tone(0x2F404040, 1.0f), t.wall1, t.flat1, 0.0f);
    if (near_a > 0.0f) {
        for (const float push : {0.02f, -0.02f}) strip(s, kNewWall, tone(0x2F604040, near_a), t.wall2, t.flat2, push);
    }
    if (near_b > 0.25f) {
        for (const float push : {0.04f, -0.04f}) strip(s, kNewWall, tone(0x2F80407F, near_b, 0x3F), t.wall3, t.flat3, push);
    }
}

// holo_link_draw and holo_link_ribbon_draw: to what it drains, and to him.
void Looks::links(const Shield& s, std::size_t level, Vec hero) {
    constexpr int kPoints = 8;
    const bool late = level >= 3;
    const std::uint32_t start = late ? 0x4080FF : 0xFF8040, end = late ? 0x101070 : 0xAF7F7F;
    for (const Link& l : s.links) {
        if (!l.drawn) continue;
        const Vec bow = {std::cos(l.angle[0]) * l.size[0], std::sin(l.angle[1]) * l.size[1], -std::sin(l.angle[2]) * l.size[2]};
        const Vec far = {std::cos(l.angle[3]) * l.size[3], std::sin(l.angle[4]) * l.size[4], -std::sin(l.angle[5]) * l.size[5]};
        std::array<Vec, kPoints> points;
        for (int i = 0; i < kPoints; ++i) points[static_cast<std::size_t>(i)] = cubic(s.at, l.end, s.at + bow, l.end + far, static_cast<float>(i) / (kPoints - 1));
        const int strength = l.left >= m_pace.ticks(1500) ? m_random.whole(16, 32) : m_random.whole(0, 16);
        const float core = m_random.between(0.01f, 0.085f) * 1.5f, glow = m_random.between(0.15f, 0.25f) * 1.5f;
        for (std::size_t i = 0; i + 1 < points.size(); ++i) {
            const float a = static_cast<float>(i) / (kPoints - 1), b = static_cast<float>(i + 1) / (kPoints - 1);
            const bool last = i + 2 == points.size();
            const auto side = [&](std::size_t p, float half, float t, int bright, float u) {
                return Side{points[p], half, with_strength(between_colours(start, end, t), bright), u};
            };
            const float u = std::fmod(static_cast<float>(i) * 0.33f, 1.0f);
            ribbon(side(i, core, a, strength, 0.0f), side(i + 1, last ? 0.0f : core, b, strength, 1.0f), Art::Band, Quad::Blend::Add);
            ribbon(side(i, glow, a, strength / 3, u), side(i + 1, last ? 0.0f : glow, b, strength / 3, u + 0.33f), Art::Band, Quad::Blend::Add);
        }
        if (!l.hero || !m_random.coin()) continue;
        const auto way = [&] {
            const auto any = [&] { return m_random.between(-1.0f, 1.0f); };
            return unit(Vec{any(), any(), any()}, kUp) * m_pace.a_tick(m_random.between(1.0f, 2.0f));
        };
        const Vec off = way();
        mote(hero, off, Art::Spark, 0x804040, 60, 80.0f, 0.0f, 0.4f, 0.4f);
        mote(hero, off, Art::Spark, 0x7F7F7F, 60, 64.0f, 0.0f, 0.2f, 0.2f);
    }
}

// holo_pulse_beam_draw.
void Looks::pulse(const Pulse& p) {
    if (!p.shown) return;
    const auto part = [&](Art art, std::uint32_t colour, float half, float least, float most) {
        const auto wide = [&] { return (m_random.either_way(least, most) + half) * 0.65f * std::max(p.strength, 0.0015f); };
        ribbon({p.tail, wide(), colour, 0.0f}, {p.head, wide(), colour, 1.0f}, art, Quad::Blend::Add);
    };
    part(Art::Beam, 0x60FF1010, 0.65f, 0.1f, 0.3f);
    part(Art::Core, 0x60DDDDDD, 0.325f, 0.05f, 0.15f);
    mote(p.head, {}, Art::Ember, 0xFF1010, 4, 96.0f, 0.0f, 1.0f, 1.0f);
}

// The glove's part of holo_glove_marker_draw, and the sparkles of holo_glove_update.
void Looks::glove(Vec at) {
    m_glove = std::remainder(m_glove + kDegree, 2.0f * kPi);
    const auto glow = [&](Art art, std::uint32_t colour, float half, float angle) { sprite(at, art, colour, half, 0.0f, angle); };
    glow(Art::Fire, 0x50505050, 0.25f, m_glove * 2.5f);
    glow(Art::Rays, 0x307F2040, 0.25f, m_glove * -1.5f);
    glow(Art::Heart, 0x307F2040, 0.25f, m_glove);
    glow(Art::Star, 0x30FF7F00, 0.18f, m_glove * 0.5f);
    glow(Art::Jag, 0x607F7F7F, 0.06f, m_random.between(-kPi, kPi));
    for (int i = 0; i < 4; ++i) {
        const auto off = [&] { return m_random.between(-0.15f, 0.15f); };
        Mote& m = mote(at + Vec{off(), off(), off()}, flat_way(0.75f), Art::Puff, 0x804020, m_random.whole(10, 30), 127.0f, 0.0f, 0.22f, 0.08f);
        m.spin = -2.0f * kSpin, m.gravity = m_pace.gravity(0.000555555569f);
    }
}

// landing_marker_draw: two squares on the ground, one turning each way.
void Looks::landing(Vec at, Vec normal, bool good) {
    const int round = m_pace.ticks(180);
    const float angle = static_cast<float>(m_ticks % round) * 2.0f * kPi / static_cast<float>(round);
    const Vec up = unit(normal, kUp);
    const Vec flat = unit(cross(up, std::fabs(up.x) < 0.9f ? Vec{1.0f, 0.0f, 0.0f} : Vec{0.0f, 1.0f, 0.0f}));
    const auto square = [&](float turn, Art art, std::uint32_t colour) {
        const Vec x = turned(flat, up, turn), y = cross(up, x);
        Quad q;
        q.picture = static_cast<int>(art), q.blend = Quad::Blend::Cover, q.hides = false;
        q.corners = {{{at - x + y, colour, {0.0f, 0.0f}}, {at - x - y, colour, {0.0f, 1.0f}},
                      {at + x + y, colour, {1.0f, 0.0f}}, {at + x - y, colour, {1.0f, 1.0f}}}};
        add(q);
    };
    square(angle, Art::MarkFirst, good ? 0x70F0F0B0 : 0x7010107F);
    square(-angle, Art::MarkSecond, good ? 0x50F0F0B0 : 0x700000AF);
}

void Looks::finish() { motes(); }

}  // namespace rac3::holo_shield
