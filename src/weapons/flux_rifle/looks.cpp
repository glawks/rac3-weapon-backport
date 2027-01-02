// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/flux_rifle/looks.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>

namespace rac3::flux_rifle {

namespace {
constexpr float kDegree = 0.017453292f;
constexpr Vec kUp = {0.0f, 0.0f, 1.0f};

// What flux_shot_spawn, flux_rifle_shot and flux_scope_beam_spawn set for each level.
struct Style {
    float half;                            // of the ribbon's core
    float spin, width;                     // how the ribbon winds: degrees a tick, and units from its middle
    std::uint32_t core, core_end, glow, glow_end;
    std::uint32_t ring_first, ring;        // the tube, and the two ribbons in it
    std::uint32_t inner_first, inner;
    std::uint32_t outer_first, outer;
    std::uint32_t sprite_low, sprite_high;
    Art sprite;
    int rays;
    std::uint32_t ray, ray_end;            // the flash
    std::uint32_t sparkle, sparkle2;
    std::uint32_t beam, spark;             // through the scope
    Art spark_art;
};
constexpr std::array<Style, kLevels> kStyles = {{
    {0.1f, 1.0f, 0.3f, 0x408000, 0xFF00FF00, 0x10FF10, 0x80408000, 0x7FFF00, 0x404010, 0x7FFF00, 0xFF7F00, 0x20FFFF, 0x00FF00,
     0, 0, Art::Bolt, 10, 0x80408020, 0x00FF00, 0xBF408020, 0xBF406020, 0xBFA0FFA0, 0x40FF20, Art::Spark1},
    {0.15f, 3.0f, 0.45f, 0x804000, 0xFFFFFF00, 0xFF1010, 0x80404000, 0x804020, 0x804020, 0x804020, 0x804020, 0x7F7F7F, 0x804020,
     0, 0, Art::Bolt, 10, 0x80804020, 0xFF0000, 0xBF804020, 0xBF604020, 0xBFFFA0A0, 0x404040, Art::Spark2},
    {0.2f, 4.0f, 0.45f, 0xFF8040, 0xFFFFFF00, 0xFF8040, 0x80404000, 0xFF2080, 0xFF2080, 0xFF2040, 0xFF2040, 0xFF2040, 0xFF7F00,
     0xFF4020, 0xFF8040, Art::Bolt, 10, 0xBF1432A0, 0x0000FF, 0xBF804020, 0xBF204080, 0xBFFF8040, 0x4080FF, Art::Spark1},
    {0.2f, 5.0f, 0.45f, 0x004080, 0xFF00FFFF, 0x1010FF, 0x80004040, 0x0000FF, 0x104040, 0x004040, 0x0000FF, 0x00FFFF, 0x0000FF,
     0x30307F, 0x307F7F, Art::Bolt, 12, 0xBF1414A0, 0x0000FF, 0xBF204080, 0xBF2040A0, 0xBFA0A0FF, 0x404040, Art::Spark3},
    {0.2f, 5.0f, 0.45f, 0x004080, 0xFF00FFFF, 0x1010FF, 0x80004040, 0x0000FF, 0x104040, 0x004040, 0x0000FF, 0x00FFFF, 0x0000FF,
     0x30307F, 0x307F7F, Art::Star, 14, 0xBF1414A0, 0x0000FF, 0xBF804020, 0xBF604020, 0xBFA0A0FF, 0x808080, Art::Spark3},
}};

std::uint32_t dimmed(std::uint32_t colour, float by) { return with_strength(colour, static_cast<float>(colour >> 24) * by); }
}  // namespace

void Looks::clear() {
    clear_art();
    m_sprites.clear();
    m_rays.clear();
}

void Looks::tick(const Rifle& rifle, bool first_person, const Eye& eye, Particles& particles, Blasts& blasts) {
    begin(eye);
    for (Sprite& s : m_sprites) --s.left, s.angle += s.spin, s.age += s.swing;
    m_sprites.erase(std::remove_if(m_sprites.begin(), m_sprites.end(), [](const Sprite& s) { return s.left <= 0; }), m_sprites.end());
    for (Ray& r : m_rays) --r.left, r.head = r.head + r.way;
    m_rays.erase(std::remove_if(m_rays.begin(), m_rays.end(), [](const Ray& r) { return r.left <= 0; }), m_rays.end());

    if (rifle.flash().any && !rifle.flash().scoped) flash(rifle.flash());
    for (const Shot& s : rifle.shots()) {
        ribbon_of(s, first_person);
        tube_of(s);
        if (s.level >= 2 && !s.over) lay(s);
    }
    if (!rifle.shots().empty()) m_ribbon_scroll = std::fmod(m_ribbon_scroll - 0.075f, 4.0f);
    for (const Landing& l : rifle.landings()) land(l, particles, blasts);
    for (const Beam& b : rifle.beams()) beam(b);
    sprites(first_person);
    rays();
    motes();
}

// As long as 1, any way: rand_direction's.
Vec Looks::any_way() {
    const float z = m_random.between(-1.0f, 1.0f), a = any_angle(), flat = std::sqrt(std::max(0.0f, 1.0f - z * z));
    return {flat * std::cos(a), flat * std::sin(a), z};
}

// ---- where it leaves the gun and where it hits ----

// particle_sparkle_update and particle_burst_update have the same rule: halfway in six ticks, and the rest slowly.
void Looks::swell(Vec at, Art art, std::uint32_t colour, int ticks, float from, float to, float spin) {
    Mote m;
    m.at = at, m.art = art, m.colour = colour & 0xFFFFFF, m.life = std::max(1, ticks);
    m.opacity = static_cast<float>(colour >> 24);
    m.size = from, m.size_end = to;
    m.angle = any_angle(), m.spin = spin * kSpin;
    m.bursts = true;
    m_motes.push_back(m);
}

void Looks::sparkles(Vec at, int ticks, int burst_ticks, std::uint32_t first, std::uint32_t second) {
    // Its bursts are drawn nearer to the eye.
    const Vec to_eye = m_eye.at - at, nearer = at + unit(to_eye, {}) * std::min(0.9f, length(to_eye) * 0.5f), above = at + kUp * 0.05f;
    swell(above, Art::Glint, first, ticks, 0.1f, 5.25f, 4.0f);
    swell(above, Art::Glint, second, ticks, 0.1f, 3.75f, -4.0f);
    swell(above, Art::Glint, 0xC0FFFFFF, ticks, 0.1f, 2.625f, 4.0f);
    swell(above, Art::Glint, 0xB0FFFFFF, ticks, 0.1f, 1.875f, -4.0f);
    swell(nearer, Art::Burst, 0x46787878, burst_ticks, 0.84f, 1.08f, 4.0f);
    swell(nearer, Art::Burst, 0x46787878, burst_ticks, 0.84f, 2.04f, -2.0f);
    swell(nearer, Art::Burst, 0x2D787878, burst_ticks, 1.8f, 2.4f, 2.0f);
}

void Looks::flash(const Flash& f) {
    const Style& style = kStyles[f.level];
    for (int i = 0; i < style.rays; ++i) {
        const Vec way = any_way();
        const int life = m_pace.ticks(m_random.whole(10, 25));
        m_rays.push_back({f.at, way * m_pace.a_tick(m_random.between(5.0f, 10.0f)), f.level, life, life});
    }
    sparkles(f.at, 14, m_pace.ticks(20), style.sparkle, style.sparkle2);
}

// particle_update_moving_ray: its head grows wider, and it is gone at once.
void Looks::rays() {
    for (const Ray& r : m_rays) {
        const Style& style = kStyles[r.level];
        const float part = static_cast<float>(r.left) / static_cast<float>(r.life);
        const Vec tail = r.head - unit(r.way) * 0.5f;
        const Vec side = unit(cross(m_eye.at - r.head, r.head - tail), {0.0f, 0.0f, 1.0f});
        const Vec head_side = side * (0.075f * (1.0f - 0.5f * part)), tail_side = side * 0.25f;
        Quad q;
        q.picture = static_cast<int>(Art::Ray), q.hides = false;
        q.corners = {{{r.head - head_side, style.ray, {0.0f, 0.0f}}, {tail - tail_side, style.ray_end, {0.0f, 1.0f}},
                      {r.head + head_side, style.ray, {1.0f, 0.0f}}, {tail + tail_side, style.ray_end, {1.0f, 1.0f}}}};
        add(q);
    }
}

void Looks::land(const Landing& l, Particles& particles, Blasts& blasts) {
    const auto jitter = [&] {
        const float x = m_random.between(-2.5f, 2.5f), y = m_random.between(-2.5f, 2.5f), z = m_random.between(-2.5f, 2.5f);
        return Vec{x, y, z};
    };
    // Towards the eye, each further off it than the last.
    const bool first = l.level == 0;
    Vec way = unit(m_eye.at - l.at) * (first ? m_random.between(3.75f, 7.5f) : m_random.between(5.0f, 10.0f));
    for (int i = 0; i < (first ? 10 : 2); ++i) {
        way = way + jitter();
        particles.add(Glare{l.at, way, m_random.whole(25, 40), 0.00405555591f});
    }
    if (first) {
        sparkles(l.at, m_pace.pal ? 0x11 : 0x15, m_pace.ticks(30), 0xBF408020, 0xBF40A020);
        return;
    }
    Blast b;
    b.at = l.at;
    b.sparks = 40, b.sparks2 = 20, b.sparks3 = 30, b.smoke = 40;
    b.glares = l.level >= 3 ? 50 : 0;
    b.debris = l.level >= 2 ? 2 : 0;
    b.scale = 0.1f + 0.1f * static_cast<float>(l.level);
    b.dome = l.level < 3;
    if (l.level == 1) b.colours = {0xF78E38, 0xF76300, 0xFF7F40, 0xFF2000, 0xFF8F00, 0xFF6430, 0x7FFFA060, 0x28FF0000, 0xFF6430};
    if (l.level == 2) b.colours = {0x388EFF, 0xF7637F, 0xFF7F00, 0xFF2000, 0xFF8F00, 0x3064FF, 0x7FFFA060, 0x28FF007F, 0xFF647F};
    b.surface = l.at, b.normal = l.normal;
    blasts.add(b, m_eye.at);
    if (l.level < 3) return;

    // What of blast_pieces_spawn is known: its sparks, shells and wreckage.
    for (int i = 0; i < 10; ++i) {
        Spark f;
        f.at = l.at;
        f.velocity = l.normal * m_random.between(8.0f, 12.0f) + unit(jitter()) * m_random.between(3.5f, 5.25f);
        f.ticks = m_random.whole(60, 120);
        f.colour = 0x4F007FFF, f.colour_end = 0x1F00007F;
        f.size = 40000.0f / 210000.0f;
        f.gravity = 0.00405555591f;
        f.trail = true;
        particles.add(f);
    }
    particles.add(Dome{l.at, {}, 30, 127, 127, 0, 48, 4.0f});
    if (length(m_eye.at - l.at) > 9.0f) {
        particles.add(Dome{l.at, {}, 16, 150, 150, 150, 32, 4.0f});
        particles.add(Dome{l.at, {}, 22, 127, 127, 80, 32, 4.0f});
    }
    particles.add(Dome{l.at, {}, 27, 255, 255, 255, 32, 2.0f});
    const float turn = any_angle(), out = m_random.between(3.0f, 6.0f), up = m_random.between(3.0f, 6.0f);
    particles.add(Debris{l.at, {std::cos(turn) * out, std::sin(turn) * out, up}, 60});
}

// ---- the trail ----

// A narrow core with a glow three times as wide, through points that wind around the shot's way: four of them for each
// tick it flew.
void Looks::ribbon_of(const Shot& s, bool first_person) {
    const int count = s.age * 4, since = s.fades - s.fade;
    if (count < 2 || s.fade <= 0) return;
    const Style& style = kStyles[s.level];
    const float strength = static_cast<float>(s.fade) / static_cast<float>(s.fades) * (first_person ? 0.5f : 1.0f);
    const std::uint32_t core = dimmed(style.core, strength), core_end = dimmed(style.core_end, strength);
    const std::uint32_t glow = dimmed(style.glow, strength), glow_end = dimmed(style.glow_end, strength);
    const Vec way = unit(s.velocity);
    const auto point = [&](int n) {
        // It winds on for as long as the point is there.
        const float angle = static_cast<float>(n) * 40.0f + style.spin * static_cast<float>(since - n / 4);
        const Vec off = n == 0 ? kUp : turned(kUp, way, angle * kDegree);
        return s.start + s.velocity * (static_cast<float>(n) * 0.25f) + off * style.width;
    };
    Vec from = point(0);
    std::uint32_t c = core, g = glow;
    for (int n = 1; n < count; ++n) {
        const Vec to = point(n);
        const float t = static_cast<float>(n) / static_cast<float>(count), u = m_ribbon_scroll;
        const std::uint32_t c2 = between_colours(core, core_end, t), g2 = between_colours(glow, glow_end, t);
        ribbon({from, style.half, c, u}, {to, style.half, c2, u + 1.0f}, Art::Soft, Quad::Blend::Add);
        ribbon({from, style.half * 3.0f, g, u}, {to, style.half * 3.0f, g2, u + 1.0f}, Art::Soft, Quad::Blend::Add);
        from = to, c = c2, g = g2;
    }
}

// A tube from the muzzle to the shot with two flat bands in it. Through the scope there is none.
void Looks::tube_of(const Shot& s) {
    const int life = m_pace.ticks(40), since = s.fades - s.fade;
    if (s.scoped || since >= life) return;
    const Style& style = kStyles[s.level];
    const float part = static_cast<float>(life - since) / static_cast<float>(life), age = static_cast<float>(since);
    const Vec way = unit(s.velocity), drift = way * (m_pace.a_tick(4.0f) * age);
    const Vec points[3] = {s.muzzle + drift, s.muzzle + s.velocity + drift, s.at};

    const Vec side = unit(cross(way, kUp), {0.0f, 1.0f, 0.0f}), up = cross(side, way);
    constexpr int kSides = 20;
    const float u = std::fmod(0.05f * age, 4.0f);
    std::uint32_t near = style.ring_first;
    const std::uint32_t far = with_strength(style.ring, part * 64.0f);
    for (int i = 1; i < 3; ++i) {
        for (int k = 0; k < kSides; ++k) {
            const auto round = [&](int n) {
                const float a = static_cast<float>(n % kSides) * 2.0f * kPi / kSides;
                return (side * std::cos(a) + up * std::sin(a)) * 0.2f;
            };
            const float v = 0.05f * static_cast<float>(k);
            Quad q;
            q.picture = static_cast<int>(Art::Tube), q.blend = Quad::Blend::Cover, q.hides = false;
            q.corners = {{{points[i] + round(k), far, {u, v}}, {points[i] + round(k + 1), far, {u, v + 0.05f}},
                          {points[i - 1] + round(k), near, {u + 4.0f, v}}, {points[i - 1] + round(k + 1), near, {u + 4.0f, v + 0.05f}}}};
            add(q);
        }
        near = far;
    }
    const auto band = [&](Art art, float half, std::uint32_t first, std::uint32_t rest, float middle, float end) {
        ribbon({points[0], half, first, middle}, {points[1], half, rest, 0.0f}, art, Quad::Blend::Add);
        ribbon({points[1], half, rest, end}, {points[2], half, rest, middle}, art, Quad::Blend::Add);
    };
    const float scroll = std::fmod(0.075f * age, 4.0f);
    band(Art::Soft, 1.0f, style.inner_first, with_strength(style.inner, part * 80.0f), 0.5f, 3.0f);
    band(Art::Wave, 0.1f, style.outer_first, with_strength(style.outer, part * 255.0f), scroll + 0.5f, scroll + 3.0f);
}

// flux_trail_sprite_add, twice a tick.
void Looks::lay(const Shot& s) {
    for (const float back : {0.0f, 0.5f}) {
        Sprite p;
        p.at = s.at - s.velocity * back;
        p.level = s.level;
        p.left = p.life = m_pace.ticks(m_random.whole(45, 60));
        p.angle = any_angle(), p.spin = m_random.either_way(1.0f, 4.0f) * kDegree;
        p.wide = m_random.between(0.3f, 0.5f), p.wide_end = m_random.between(0.75f, 1.25f);
        p.high = m_random.between(0.3f, 0.5f), p.high_end = m_random.between(0.75f, 1.25f);
        p.age = 0.0f, p.swing = m_random.between(1.0f, 2.0f) * kDegree, p.wobble = m_random.between(0.1f, 0.25f);
        m_sprites.push_back(p);
    }
}

void Looks::sprites(bool first_person) {
    for (const Sprite& s : m_sprites) {
        const Style& style = kStyles[s.level];
        const float t = static_cast<float>(s.left) / static_cast<float>(s.life);
        const std::uint32_t colour = with_strength(between_colours(style.sprite_low, style.sprite_high, std::fabs(std::sin(t * 2.0f * kPi))),
                                                   t * (first_person ? 32.0f : 64.0f));
        const float wide = (s.wide_end + (s.wide - s.wide_end) * t) * (1.0f + s.wobble * std::cos(s.age)), high = s.high_end + (s.high - s.high_end) * t;
        const Vec front = unit(m_eye.at - s.at), flat = unit(cross(front, kUp), {0.0f, 1.0f, 0.0f});
        const Vec across = turned(flat, front, s.angle), side = across * wide, up = cross(across, front) * high;
        Quad q;
        q.picture = static_cast<int>(style.sprite), q.blend = Quad::Blend::Cover, q.hides = false;
        q.corners = {{{s.at - side + up, colour, {0.0f, 0.0f}}, {s.at - side - up, colour, {0.0f, 1.0f}},
                      {s.at + side + up, colour, {1.0f, 0.0f}}, {s.at + side - up, colour, {1.0f, 1.0f}}}};
        add(q);
    }
}

// ---- through the scope ----

// fx_beam_rings with beam_piece_draw_lod: a beam in pieces that face the eye, the first one short and half as thick. Up to
// 80 units away RAC3 multiplies its picture with the same picture moved on, once for a core and once for each side, which
// this cannot: kCore and kSide are the one picture that comes closest to those products, as worked out from RAC3's own.
void Looks::beam_line(const Beam& b, float half, std::uint32_t glow) {
    constexpr float kFirst = 0.55f, kPiece = 8.4f, kRepeat = 1.2f, kNear = 80.0f;
    constexpr std::uint32_t kLight = 0xBFB0B0B0;
    struct Strip {
        float off, half, strength;  // the first two in halves of the beam's width
    };
    constexpr Strip kCore = {0.0f, 0.5f, 1.0f}, kSide = {0.3f, 0.55f, 0.62f}, kFar = {0.0f, 1.0f, 1.0f};
    const Vec across = unit(cross(m_eye.at - b.from, b.way), {0.0f, 0.0f, 1.0f});
    float at = 0.0f;
    while (at < kBeamSeen - 0.05f) {
        const float to = at <= 0.0f ? kFirst : std::min(at + kPiece, kBeamSeen), size = at <= 0.0f ? half * 0.5f : half;
        // Each piece's picture goes on from the last one's, but stays small.
        const auto strip = [&](const Strip& s, float sign, std::uint32_t colour, float scrolled) {
            const float u = std::fmod(at / kRepeat, 1.0f) + 1.0f - scrolled;
            const Vec from = b.from + across * (sign * s.off * size);
            const std::uint32_t with = with_strength(colour, static_cast<float>(colour >> 24) * s.strength);
            ribbon({from + b.way * at, s.half * size, with, u}, {from + b.way * to, s.half * size, with, u + (to - at) / kRepeat}, Art::Soft,
                   Quad::Blend::Add);
        };
        if (length(b.from + b.way * ((at + to) * 0.5f) - m_eye.at) < kNear) {
            strip(kCore, 1.0f, kLight, m_beam_scroll[0]);
            strip(kSide, 1.0f, glow, m_beam_scroll[1]);
            strip(kSide, -1.0f, glow, m_beam_scroll[1]);
        } else {
            strip(kFar, 1.0f, kLight, m_beam_scroll[0]);
        }
        at = to;
    }
}

void Looks::beam(const Beam& b) {
    // Its counter when RAC3 draws it.
    const int age = b.age, seen = m_pace.pal ? 17 : 20;
    if (age <= 0) return;
    const Style& style = kStyles[b.level];
    if (b.level >= kExplodes && age < seen) {
        // flux_scope_beam_rings: wider until the last ticks.
        const int left = seen - age, late = m_pace.pal ? 5 : 6, grown = std::min(age, seen - late), shrunk = age - grown;
        const float scale = 0.2f + 0.05f * static_cast<float>(grown - shrunk);
        const Vec side = unit(cross(kUp, b.way), {0.0f, 1.0f, 0.0f}), up = cross(b.way, side);
        constexpr float kLong = 15.0f, kSteps[3] = {0.15f, 0.1f, 0.05f};
        for (int i = 0; i < 3; ++i) m_ring_scroll[i] = std::fmod(m_ring_scroll[i] + kSteps[i], 1.0f);
        const auto rings = [&](float turn, float size, Art art, std::uint32_t colour, int many, float scroll) {
            fan(b.from + b.way * kLong, turned(side, b.way, turn) * (scale * size), turned(up, b.way, turn) * (scale * size), b.way * -kLong, art,
                colour, left, many, scroll);
        };
        rings(kPi / 4.0f, 1.0f, Art::Wave, 0x204080, 8, m_ring_scroll[0]);
        rings(-kPi / 4.0f, 1.0f, Art::Wave, 0x104080, 8, m_ring_scroll[1]);
        rings(-kPi / 4.0f, 1.0f, Art::Wave, 0x204080, 8, m_ring_scroll[2]);
        rings(-kPi / 4.0f, 1.1f, Art::Lava, 0x80C4FF, 6, m_ring_scroll[0]);
    }
    if (age >= seen) return;
    constexpr int kComes = 2, kGoes = 5;
    const int going = age - (m_pace.pal ? 8 : 10);
    const float wide = going >= 0 ? 1.0f - static_cast<float>(going) / kGoes : age < kComes ? static_cast<float>(age) / kComes * 1.25f : 1.0f;
    if (wide > 0.0f) {
        m_beam_scroll[0] = std::fmod(m_beam_scroll[0] + 0.08f, 1.0f), m_beam_scroll[1] = std::fmod(m_beam_scroll[1] + 0.042f, 1.0f);
        beam_line(b, 0.25f * wide, style.beam);
    }
    for (int i = 0; i < 40; ++i) {
        Mote m;
        m.at = b.from + b.way * m_random.between(0.0f, 0.75f * kBeamSeen);
        m.art = style.spark_art, m.colour = style.spark;
        m.life = m_pace.ticks(m_random.whole(10, 15));
        m.opacity = 47.0f;
        m.size = m_random.between(0.125f, 0.5f), m.size_end = m_random.between(0.35f, 0.75f);
        m.angle = any_angle(), m.spin = static_cast<float>(m_random.whole(-5, 5)) * kSpin;
        m_motes.push_back(m);
    }
}

}  // namespace rac3::flux_rifle
