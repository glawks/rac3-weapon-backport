// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/disc_blade/looks.hpp"

#include <algorithm>
#include <cmath>

namespace rac3::disc_blade {

namespace {
constexpr float kPi = 3.1415927f, kDegree = 0.017453292f;
constexpr float kSeen = 96.0f;     // units: nothing is drawn further off
constexpr float kNearest = 0.05f;  // units ahead of the eye
constexpr int kSmoke = 0x17, kSpark = 0x35, kBlast = 0x5C;  // kinds of particle
// approximation: disc_blade_sprite_glow_size, _core_size and _roll_degrees are in RAC3's data and not read yet.
constexpr float kGlowSize = 0.6f, kCoreSize = 0.3f, kGlowTurn = 5.0f * kDegree;

// Levels count from 0: V3 and V4 are blue where the others are orange.
bool blue(std::size_t level) { return level == 2 || level == 3; }
bool last(std::size_t level) { return level >= 4; }

// colour_lerp
std::uint32_t mixed(std::uint32_t from, std::uint32_t to, float part) {
    std::uint32_t out = 0;
    for (int shift = 0; shift < 32; shift += 8) {
        const float a = static_cast<float>(from >> shift & 0xFF), b = static_cast<float>(to >> shift & 0xFF);
        out |= static_cast<std::uint32_t>(a + (b - a) * std::clamp(part, 0.0f, 1.0f)) << shift;
    }
    return out;
}
}  // namespace

float glow_turn(int ticks) { return std::remainder(static_cast<float>(ticks) * kGlowTurn, 2.0f * kPi); }

void Looks::begin(const Eye& eye) {
    m_eye = eye;
    m_quads.clear();
    m_glints.clear();
    ++m_ticks;
}

void Looks::clear() {
    m_quads.clear();
    m_glints.clear();
    m_ribbons.clear();
    m_blasts.clear();
}

void Looks::add(const Quad& q) {
    for (const Quad::Corner& c : q.corners) {
        if (dot(c.at - m_eye.at, m_eye.forward) < kNearest) return;
    }
    m_quads.push_back(q);
}

void Looks::draw(const std::vector<Disc>& discs) {
    for (Ribbon& r : m_ribbons) r.here = false;
    for (const Disc& d : discs) {
        if (d.age == 0) continue;  // it has not flown yet
        const Vec off = d.position - m_eye.at;
        if (length(off) < kSeen && dot(off, m_eye.forward) > -0.5f) {
            glows(d);
            smoke(d);
        }
        ribbon(d);
    }
    m_ribbons.erase(std::remove_if(m_ribbons.begin(), m_ribbons.end(), [](const Ribbon& r) { return !r.here; }), m_ribbons.end());
}

// ---- the glows ----

// fx_billboard: one of size 1 reaches 1 to each side, and is 0.08 nearer than its place.
void Looks::sprite(Vec at, Art art, std::uint32_t colour, float size, float angle) {
    const Vec front = unit(m_eye.at - at);
    const Vec level = unit(cross(front, m_eye.up), {0.0f, 1.0f, 0.0f}), upright = cross(level, front);
    const Vec side = turned(level, front, angle) * size, up = turned(upright, front, angle) * size;
    const Vec middle = at + front * 0.08f;
    Quad q;
    q.picture = static_cast<int>(art);
    q.corners[0] = {middle - side + up, colour, {0.0f, 0.0f}};
    q.corners[1] = {middle - side - up, colour, {0.0f, 1.0f}};
    q.corners[2] = {middle + side + up, colour, {1.0f, 0.0f}};
    q.corners[3] = {middle + side - up, colour, {1.0f, 1.0f}};
    add(q);
}

void Looks::glows(const Disc& d) {
    if (last(d.level)) return;
    const float phase = d.phase + glow_turn(d.age);
    const std::uint32_t glow = blue(d.level) ? 0x20FF2020 : 0x207F7F7F, star = blue(d.level) ? 0x10FF7F00 : 0x10007FFF;
    for (const float turns : {-1.5f, 0.5f, 2.5f}) sprite(d.position, Art::Glow, glow, kGlowSize, phase * turns);
    for (const float turns : {0.5f, -0.5f}) sprite(d.position, Art::Star, star, 0.36f, phase * turns);
    sprite(d.position, Art::Core, 0x507F7F7F, kCoreSize, m_random.between(-kPi, kPi));
}

// ---- what it leaves behind ----

void Looks::ribbon(const Disc& d) {
    if (d.level == 0) return;
    const std::size_t most = last(d.level) ? 4 : kPlaces;
    auto known = std::find_if(m_ribbons.begin(), m_ribbons.end(), [&](const Ribbon& r) { return r.id == d.id; });
    if (known == m_ribbons.end()) {
        Ribbon fresh;
        fresh.id = d.id;
        fresh.across = d.forward * 0.5f;  // for as long as it flies, as RAC3 keeps its first turn
        m_ribbons.push_back(fresh);
        known = m_ribbons.end() - 1;
    }
    Ribbon& r = *known;
    r.here = true;
    // All discs keep a place in the same ticks, one every 6, and at V5 every 4.
    const std::uint32_t part = m_ticks % static_cast<std::uint32_t>(most);
    if (part == 0) {
        for (std::size_t i = most - 1; i > 0; --i) r.places[i] = r.places[i - 1];
        r.count = std::min(r.count + 1, most);
    }
    r.places[0] = d.position;
    if (r.count < 2) return;

    Art art = Art::Ribbon;
    std::uint32_t head = 0x6F4080FF, tail = 0x20FF;
    if (d.level == 2) art = Art::LaterRibbon, head = 0x6FFF8040, tail = 0xFF2000;
    if (d.level == 3) art = Art::LastRibbon, head = 0x4FFF1020, tail = 0xFF0000;
    if (last(d.level)) art = Art::LastRibbon, head = 0x4F2010FF, tail = 0xFF;
    // Its head has the second place's colour, and the rest go on between two places.
    const float step = 1.0f / static_cast<float>(r.count - 1);
    float along = step * static_cast<float>(part) / static_cast<float>(most);
    std::uint32_t before = mixed(head, tail, step);
    for (std::size_t i = 1; i < r.count; ++i) {
        const std::uint32_t now = mixed(head, tail, along);
        along = std::min(along + step, 1.0f);
        // approximation: which way its picture lies on it is in RAC3's data (trail_ribbon_uv_u) and not read yet.
        Quad q;
        q.picture = static_cast<int>(art);
        q.corners[0] = {r.places[i - 1] + r.across, before, {0.0f, 0.0f}};
        q.corners[1] = {r.places[i - 1] - r.across, before, {0.0f, 1.0f}};
        q.corners[2] = {r.places[i] + r.across, now, {1.0f, 0.0f}};
        q.corners[3] = {r.places[i] - r.across, now, {1.0f, 1.0f}};
        add(q);
        before = now;
    }
}

void Looks::smoke(const Disc& d) {
    if (last(d.level)) return;
    const float step = length(d.velocity);
    // A little over, or 0.3 would make 2.
    const int count = static_cast<int>(step / 0.1f + 0.001f);
    const Vec apart = count > 0 ? unit(d.position - d.before, {}) * (step / static_cast<float>(count)) : Vec{};
    for (int i = 0; i < count; ++i) {
        const bool light = m_random.coin();
        Ember e;
        e.at = d.before + apart * static_cast<float>(i);
        e.velocity = {0.0f, 0.0f, m_random.between(0.1f, 0.2f)};
        e.ticks = m_random.whole(3, 6);
        e.opacity = light ? 64 : 96;
        e.colour = blue(d.level) ? (light ? 0xFF7F40 : 0xFF4040) : (light ? 0x407FFF : 0x4040FF);
        e.spin = static_cast<int>(m_random.either_way(1.0f, 3.0f));
        e.size = 0.3f;
        e.growth = 10000.0f;
        e.w = 0.0f;
        e.picture = {kSmoke, 0};
        e.smoke = !light;
        m_particles.add(e);
    }
    if (!m_random.coin()) return;
    Spark s;
    s.at = d.position;
    // Speeds here are units a second: 60 times NTSC-U's.
    const auto off = [&] { return m_random.either_way(0.0f, 6.0f); };
    s.velocity = d.velocity * -2.0f + Vec{off(), off(), off() + 3.0f};
    const bool first = m_random.coin();
    s.colour = blue(d.level) ? (first ? 0x7FFF7F40 : 0x7FFFDF80) : (first ? 0x7F407FFF : 0x7F80DFFF);
    s.colour_end = blue(d.level) ? 0xFF0000 : 0xFF;
    s.ticks = m_random.whole(10, 20);
    s.size = 0.45f;
    s.gravity = 0.00166666671f;
    s.picture = {kSpark, 0};
    m_particles.add(s);
}

// ---- a bounce ----

void Looks::glance(const Disc& d) {
    const Vec to_eye = unit(m_eye.at - d.position);
    // RAC2 has the line of light, but not the two kinds RAC3 makes of it here. These do not fall, and change
    // their colour in RAC2's own time.
    const auto streak = [&](Vec velocity, float length_, std::uint32_t colour, std::uint32_t colour_end) {
        Streak s;
        s.head = d.position;
        s.tail = d.position - unit(velocity) * length_;
        s.velocity = velocity * 60.0f;
        s.colour = colour, s.colour_end = colour_end;
        m_particles.add(s);
    };
    if (d.level < 2) {
        Vec velocity = to_eye * m_random.between(0.1f, 0.2f);
        const auto off = [&] { return m_random.between(-0.05f, 0.05f); };
        for (int i = 0; i < 15; ++i) {
            velocity = velocity + Vec{off(), off(), off()};
            streak(velocity, 0.9f, 0x7FFFFFFF, 0x7FFFFFFF);
        }
        return;
    }
    const bool red = last(d.level);
    for (int i = 0; i < 10; ++i) {
        const float z = m_random.between(-1.0f, 1.0f), a = m_random.between(-kPi, kPi), flat = std::sqrt(1.0f - z * z);
        streak(Vec{flat * std::cos(a), flat * std::sin(a), z} * m_random.between(0.0833333358f, 0.166666672f), 0.9f,
               red ? 0x80204080 : 0x80804020, red ? 0xFF : 0xFF0000);
    }
    const Vec at = d.position + to_eye * 0.4f;
    const auto glint = [&](float size, int opacity, std::uint32_t colour, int spin) {
        Glint g;
        g.at = at;
        g.ticks = 14;
        g.colour = colour, g.opacity = opacity;
        g.spin = spin;
        g.size = 0.1f, g.size_end = size;
        m_glints.push_back(g);
    };
    glint(3.5f, 0xBF, red ? 0x2040FF : 0x804020, 1);
    glint(2.5f, 0xBF, red ? 0x2040FF : 0x604020, -1);
    glint(1.75f, 0xC0, 0xFFFFFF, 1);
    glint(1.25f, 0xB0, 0xFFFFFF, -1);
    const auto flare = [&](float size, float size_end, int opacity, int spin) {
        Flare f;
        f.at = at;
        f.ticks = 20;
        f.colour = 0x787878, f.opacity = opacity;
        f.spin = spin;
        f.size = size, f.size_end = size_end;
        f.picture = {kBlast, 2};
        m_particles.add(f);
    };
    flare(0.7f, 0.9f, 0x46, 2);
    flare(0.7f, 1.7f, 0x46, -1);
    flare(1.5f, 2.0f, 0x2D, 1);
}

// The end of disc_blade_projectile_update. V4's shakes the camera too and bends the light around it, which
// Blasts cannot.
void Looks::burst(const Disc& d, Vec ground, Vec normal) {
    Blast b;
    b.at = d.position;
    b.sparks = b.sparks2 = b.sparks3 = 1;
    if (last(d.level)) {
        b.scale = 0.5f;
        b.smoke = 10;
        b.colours = {0x384EFF, 0x33FF, 0x404FFF, 0x20FF, 0x8FFF, 0x30FF, 0x7F60A0FF, 0x280000FF, 0x30FF};
        m_blasts.add(b, m_eye.at);
        return;
    }
    b.smoke = 20;
    b.dome = true;
    if (d.level >= 2) {
        b.colours = {0xF78E38, 0xF76300, 0xFF7F40, 0xFF2000, 0xFF8F00, 0xFF6430, 0x7FFFA060, 0x28FF0000, 0xFF6430};
    }
    if (d.level == 3) {
        b.scale = 0.5f;
        b.sparks = 25, b.sparks2 = b.sparks3 = 20;
        b.glares = 45;
        b.ground_burst = true;
        b.surface = ground, b.normal = normal;
    } else {
        b.scale = 0.3f;
        b.debris = 1;
    }
    m_blasts.add(b, m_eye.at);
}

}  // namespace rac3::disc_blade
