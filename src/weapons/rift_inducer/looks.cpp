// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/rift_inducer/looks.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace rac3::rift_inducer {

namespace {
constexpr float kPi = 3.1415927f, kDegree = 0.017453292f;
constexpr float kSize = 0.5f;       // of every hole
constexpr float kShot = 0.4f;       // of a shot
constexpr float kSeen = 96.0f;      // units: nothing is drawn further off
constexpr int kSmoke = 0x17, kSpark = 0x35, kSparkle = 0x5B, kGone = 0x59, kChip = 0x61;  // kinds of particle
constexpr float kNearest = 0.05f;   // units ahead of the eye
constexpr std::uint32_t kFull = 0x80;
// From 0x60 of opacity on the game's quads hide what is drawn behind them later.
constexpr float kHides = 0x5F / 128.0f;

float wrapped(float angle) { return std::remainder(angle, 2.0f * kPi); }

std::uint32_t with_opacity(std::uint32_t colour, float opacity) {
    return (colour & 0xFFFFFF) | static_cast<std::uint32_t>(std::lround(std::clamp(opacity, 0.0f, 1.0f) * 128.0f)) << 24;
}

// The axes of something that faces the eye.
struct Facing {
    Vec front, side, up;
    Facing(Vec at, Vec eye, Vec above, float turn) {
        front = unit(eye - at);
        side = unit(cross(front, above), {0.0f, 1.0f, 0.0f});
        up = cross(side, front);
        side = turned(side, front, turn);
        up = turned(up, front, turn);
    }
};

// Where the straight lines through `value(0 to 1)` have to bend to be near it everywhere.
template <class Value>
std::vector<float> bends(Value value) {
    constexpr int kSteps = 32;
    std::array<float, kSteps + 1> all{};
    for (int i = 0; i <= kSteps; ++i) all[static_cast<std::size_t>(i)] = value(static_cast<float>(i) / kSteps);
    std::vector<int> kept = {0, kSteps};
    for (std::size_t i = 0; i + 1 < kept.size() && kept.size() < 9;) {
        const int from = kept[i], to = kept[i + 1];
        int worst = -1;
        float most = 0.08f;
        for (int k = from + 1; k < to; ++k) {
            const float t = static_cast<float>(k - from) / static_cast<float>(to - from);
            const float a = all[static_cast<std::size_t>(from)], b = all[static_cast<std::size_t>(to)];
            const float off = std::fabs(all[static_cast<std::size_t>(k)] - (a + (b - a) * t));
            if (off > most) most = off, worst = k;
        }
        if (worst < 0) {
            ++i;
        } else {
            kept.insert(kept.begin() + static_cast<std::ptrdiff_t>(i) + 1, worst);
        }
    }
    std::vector<float> out;
    for (const int k : kept) out.push_back(static_cast<float>(k) / kSteps);
    return out;
}

// A mask's opacity at `r` from its middle, over all ways around it.
float around(const EffectPicture& mask, float r) {
    float total = 0.0f;
    for (int i = 0; i < 16; ++i) {
        const float a = static_cast<float>(i) * kPi / 8.0f;
        total += mask.opacity(0.5f + 0.5f * r * std::cos(a), 0.5f + 0.5f * r * std::sin(a));
    }
    return total / 16.0f;
}
}  // namespace

const std::vector<EffectPicture>& Looks::use(std::vector<EffectPicture> pictures) {
    m_pictures = std::move(pictures);
    // The mask alone says how strong a disc is.
    EffectPicture& disc = m_pictures[static_cast<std::size_t>(Art::Disc)];
    for (std::size_t i = 3; i < disc.palette.size(); i += 4) disc.palette[i] = kFull;
    m_ring_steps = bends([&](float r) { return around(picture(Art::Ring), r); });
    m_disc_steps = bends([&](float r) { return around(picture(Art::DiscMask), r / 1.4f); });
    m_lens_steps = bends([&](float v) { return picture(Art::LensMask).opacity(0.5f, v); });
    return m_pictures;
}

void Looks::begin(const Eye& eye, OnScreen on_screen) {
    m_eye = eye;
    m_on_screen = std::move(on_screen);
    m_quads.clear();
}

void Looks::clear() {
    m_quads.clear();
    m_holes.clear();
}

Vec Looks::any_way() {
    const float z = m_random.between(-1.0f, 1.0f), a = any_angle(), flat = std::sqrt(std::max(0.0f, 1.0f - z * z));
    return {flat * std::cos(a), flat * std::sin(a), z};
}

bool Looks::in_sight(Vec at) const {
    return length(at - m_eye.at) < kSeen && dot(at - m_eye.at, m_eye.forward) > -kSize;
}

void Looks::add(const Quad& q) {
    bool seen = false;
    for (const Quad::Corner& c : q.corners) {
        if (dot(c.at - m_eye.at, m_eye.forward) < kNearest) return;
        seen = seen || (c.colour >> 24) != 0;
    }
    if (seen) m_quads.push_back(q);
}

// ---- pieces ----

// A sprite of size 1 reaches 1 to each side (NTSC-U 0x1D7C50).
void Looks::sprite(Vec at, Art art, std::uint32_t colour, float size, float nearer, float angle, Quad::Blend blend) {
    const Facing f(at, m_eye.at, m_eye.up, angle);
    const Vec middle = at + f.front * nearer, side = f.side * size, up = f.up * size;
    Quad q;
    q.picture = static_cast<int>(art), q.blend = blend;
    q.corners[0] = {middle - side + up, colour, {0.0f, 0.0f}};
    q.corners[1] = {middle - side - up, colour, {0.0f, 1.0f}};
    q.corners[2] = {middle + side + up, colour, {1.0f, 0.0f}};
    q.corners[3] = {middle + side - up, colour, {1.0f, 1.0f}};
    add(q);
}

void Looks::beam(Vec from, Vec to, float width, float width_end, std::uint32_t colour, std::uint32_t colour_end, float along) {
    const Vec across = unit(cross(to - from, unit(m_eye.at - from)), {});
    Quad q;
    q.picture = static_cast<int>(Art::Beam);
    q.corners[0] = {from + across * width, colour, {along, 0.0f}};
    q.corners[1] = {from - across * width, colour, {along, 1.0f}};
    q.corners[2] = {to + across * width_end, colour_end, {along + 1.0f, 0.0f}};
    q.corners[3] = {to - across * width_end, colour_end, {along + 1.0f, 1.0f}};
    add(q);
}

// func_L01_0040AAC8: a turning picture under a round mask.
void Looks::disc(Vec at, std::uint32_t colour, float roll, float angle, float nearer) {
    constexpr int kSides = 16;
    constexpr float kReach = 0.5f / 1.4f;  // of the picture that shows
    const Facing f(at, m_eye.at, m_eye.up, roll);
    const float c = std::cos(angle), s = std::sin(angle);
    const auto corner = [&](int i, float r) {
        const float a = static_cast<float>(i % kSides) * 2.0f * kPi / kSides, y = r * std::cos(a), z = r * std::sin(a);
        const float mask = picture(Art::DiscMask).opacity(0.5f + y * kReach, 0.5f + z * kReach);
        return Quad::Corner{at + f.front * nearer + f.side * (y * kShot) + f.up * (z * kShot), with_opacity(colour, mask),
                            {0.5f + (y * c - z * s) * kReach, 0.5f + (z * c + y * s) * kReach}};
    };
    Quad q;
    q.picture = static_cast<int>(Art::Disc);
    for (std::size_t r = 0; r + 1 < m_disc_steps.size(); ++r) {
        for (int i = 0; i < kSides; ++i) {
            q.corners = {corner(i, m_disc_steps[r]), corner(i + 1, m_disc_steps[r]), corner(i, m_disc_steps[r + 1]),
                         corner(i + 1, m_disc_steps[r + 1])};
            add(q);
        }
    }
}

// func_L01_00376178: the level behind it, drawn larger or smaller, under a ring.
void Looks::ring(Vec at, float size, float angle, float stretch) {
    constexpr int kSides = 20;
    constexpr float kNearer = 0.5f;
    if (size <= 0.0f) return;
    const Facing f(at, m_eye.at, m_eye.level_up, angle);
    const Vec middle = at + f.front * kNearer;
    struct Point {
        Vec at;
        Uv uv;
        float opacity;
    };
    const auto points_at = [&](float r) {
        std::array<Point, kSides + 1> all{};
        for (int i = 0; i <= kSides; ++i) {
            const float a = static_cast<float>(i % kSides) * 2.0f * kPi / kSides, y = r * std::cos(a), z = r * std::sin(a);
            const Vec out = (f.side * y + f.up * z) * size;
            Point& p = all[static_cast<std::size_t>(i)];
            p = {middle + out, {}, picture(Art::Ring).opacity(0.5f + 0.5f * y, 0.5f + 0.5f * z)};
            const Vec shown = middle + out * stretch;
            if (dot(shown - m_eye.at, m_eye.forward) >= kNearest) p.uv = m_on_screen(shown);
        }
        return all;
    };
    Quad q;
    q.blend = Quad::Blend::Cover;
    auto inner = points_at(m_ring_steps[0]);
    for (std::size_t r = 1; r < m_ring_steps.size(); ++r) {
        const auto outer = points_at(m_ring_steps[r]);
        for (std::size_t i = 0; i < kSides; ++i) {
            const Point* const corners[] = {&inner[i], &inner[i + 1], &outer[i], &outer[i + 1]};
            // It is nearer than the rays and the glow, which come later and must not be hidden: a strong
            // piece is drawn twice.
            Quad again = q;
            for (std::size_t k = 0; k < 4; ++k) {
                const float all = std::min(corners[k]->opacity, 1.0f), once = std::min(all, kHides);
                const float rest = std::min(1.0f - (1.0f - all) / (1.0f - once), kHides);
                q.corners[k] = {corners[k]->at, with_opacity(0x808080, once), corners[k]->uv};
                again.corners[k] = {corners[k]->at, with_opacity(0x808080, rest), corners[k]->uv};
            }
            add(q);
            add(again);
        }
        inner = outer;
    }
}

// What bends the level behind a hole: 32 wedges behind it, whose middle shows what is nearer to their rims.
void Looks::lens(const Hole& h, Vec at) {
    constexpr int kWedges = 32;
    const float bent = (1.0f - std::cos(h.grown * kPi)) * 0.5f * 0.6f;
    const Vec back = unit(at - m_eye.at) * (h.grown + 0.5f);
    const Vec wide = unit(cross(back, m_eye.level_up), {0.0f, 1.0f, 0.0f}) * (h.grown + 1.0f);
    const Vec tall = unit(cross(wide, back)) * (h.grown + 0.5f);
    const Vec middle = at + back - unit(wide) * 0.05f;
    const Uv apex = m_on_screen(middle);
    const auto rim = [&](int i) {
        const float a = h.lens_turn + static_cast<float>(i % kWedges) * 2.0f * kPi / kWedges;
        return middle + wide * std::cos(a) + tall * std::sin(a);
    };
    Quad q;
    q.blend = Quad::Blend::Cover;
    const EffectPicture& mask = picture(Art::LensMask);
    for (int i = 0; i < kWedges; ++i) {
        const Vec from = rim(i), to = rim(i + 1);
        const auto ahead = [&](Vec p) { return dot(p - m_eye.at, m_eye.forward) >= kNearest; };
        if (!ahead(from) || !ahead(to) || !ahead(middle)) continue;
        const Uv a = m_on_screen(from), b = m_on_screen(to);
        const Uv pull = {((a.u + b.u) * 0.5f - apex.u) * bent, ((a.v + b.v) * 0.5f - apex.v) * bent};
        // `v` from 0 at the rim to 1 at the middle.
        const auto corner = [&](Vec edge, float v) {
            const Vec p = edge + (middle - edge) * v;
            const Uv own = m_on_screen(p);
            return Quad::Corner{p, with_opacity(0x808080, mask.opacity(0.5f, v)), {own.u + pull.u * v, own.v + pull.v * v}};
        };
        for (std::size_t s = 0; s + 1 < m_lens_steps.size(); ++s) {
            const float outer = m_lens_steps[s], inner = m_lens_steps[s + 1];
            q.corners = {corner(from, outer), corner(to, outer), corner(from, inner), corner(to, inner)};
            add(q);
        }
    }
}

void Looks::rays(Hole& h, Vec at, float grow, std::uint32_t inner, float width, float wider) {
    for (std::size_t i = 0; i < kRays; ++i) {
        h.radius = std::min(h.radius + grow, kSize * 3.0f);  // for each ray, as RAC3's does
        h.ray[i] = turned(h.ray[i], h.base[i], h.step[i]);
        if (h.radius > 0.0f) beam(at + h.ray[i] * h.radius, at, width, width * wider, 0x2020FF, inner, h.along);
    }
    h.along -= m_random.between(0.025f, 0.035f);
    if (h.along <= -8.0f) h.along += 8.0f;
}

// ---- the shot ----

void Looks::flight(const Rift& r) {
    const auto turn = [&](float& angle, float from, float to) { angle = wrapped(angle + m_random.between(from, to) * kDegree); };
    turn(m_roll_first, -1.0f, -0.5f), turn(m_turn_first, -2.0f, -1.0f);
    turn(m_roll_second, -1.5f, -1.0f), turn(m_turn_second, -2.5f, -1.5f);
    turn(m_roll_third, -1.5f, -0.5f), turn(m_turn_third, -1.5f, -0.5f);
    const Vec at = r.position;
    sprite(at, Art::Spiral, 0x6FFF4040, kShot * 1.2f, 0.01f, m_turn_second);
    sprite(at, Art::Spiral, 0x7FFF0032, kShot * 0.7f, 0.01f, -m_turn_first);
    sprite(at, Art::Spiral, 0x7F701010, kShot * 0.2f, 0.01f, m_turn_first);
    sprite(at, Art::Swirl, 0x7F204080, kShot * 0.7f, 0.01f, m_turn_second);
    disc(at, 0xFF0032, m_roll_first, m_turn_first, 0.0f);
    disc(at, 0x804020, m_roll_second, m_turn_second, 0.05f);
    disc(at, 0x20207F, m_roll_third, m_turn_third, 0.1f);
    sprite(at, Art::Glow, 0x3FFF2040, kShot * 1.4f, 0.01f, any_angle());
}

void Looks::trail(const Rift& r) {
    const float step = length(r.velocity);
    const int count = static_cast<int>(step / 0.1f);
    const Vec apart = count > 0 ? unit(r.position - r.before, {}) * (step / static_cast<float>(count)) : Vec{};
    for (int i = 0; i < count; ++i) {
        Ember e;
        e.at = r.before + apart * static_cast<float>(i);
        e.velocity = m_eye.level_up * -m_random.between(0.1f, 0.2f);
        e.ticks = m_random.whole(3, 6);
        const bool light = m_random.coin();
        e.opacity = light ? 0x60 : 0x7F;
        e.colour = light ? 0xFF7F40 : 0xFF4040;
        e.spin = static_cast<int>(m_random.either_way(1.0f, 3.0f));
        e.size = 0.3f;
        e.growth = 10000.0f;
        e.w = 0.0f;
        e.picture = {kSmoke, 0};
        e.smoke = true;
        m_particles.add(e);
    }
    if (static_cast<float>(r.timer) < m_second && m_random.coin()) {
        Spark s;
        s.at = r.position;
        s.velocity = unit(r.velocity, {}) * -2.0f;
        const auto off = [&] { return m_random.either_way(0.0f, 6.0f); };
        s.velocity = s.velocity + Vec{off(), off(), off() + 3.0f};
        s.colour = m_random.coin() ? 0x7F407FFF : 0x7F80DFFF;
        s.colour_end = 0xFF;
        s.ticks = m_random.whole(10, 20);
        s.size = 0.45f;
        s.gravity = 0.00166666671f;
        s.picture = {kSpark, 0};
        m_particles.add(s);
    }
    // Three puffs around it, turning at 500 degrees a second about each axis.
    m_trail_turn = wrapped(m_trail_turn + 500.0f * kDegree / m_second);
    const float a = m_trail_turn;
    for (const Vec p : {Vec{0.866f, 0.0f, 0.0f}, Vec{-0.433f, 0.75f, 0.0f}, Vec{-0.433f, -0.75f, 0.0f}}) {
        const Vec out = unit(turned(turned(turned(p, {1, 0, 0}, a), {0, 1, 0}, a), {0, 0, 1}, a));
        Flame f;
        f.at = r.timer >= 6 ? r.position + out * 0.4f : r.position;
        f.velocity = r.timer >= 6 ? out * 0.1f : Vec{};
        f.ticks = 15;
        f.colour = 0x801020;
        f.spin = static_cast<int>(m_random.either_way(2.0f, 5.0f));
        f.opacity = 0x6F, f.opacity_end = 0;
        f.size = 0.3f, f.size_end = m_random.between(0.12f, 0.18f);
        f.kind = 6;
        f.smoke = m_random.whole(0, 3) == 0;
        m_particles.add(f);
    }
}

// ---- the hole ----

void Looks::draw(const std::vector<Rift>& rifts, World& world) {
    // The furthest first: a nearer one bends it too.
    std::vector<const Rift*> order;
    for (const Rift& r : rifts) order.push_back(&r);
    std::sort(order.begin(), order.end(), [this](const Rift* a, const Rift* b) {
        return length(a->position - m_eye.at) > length(b->position - m_eye.at);
    });
    for (Hole& h : m_holes) h.here = false;
    for (const Rift* r : order) {
        const Vec at = r->position;
        const bool seen = in_sight(at);
        if (r->state == Rift::State::Flying || r->state == Rift::State::Opening) {
            if (!seen) continue;
            flight(*r);
            trail(*r);
            continue;
        }
        const auto known = std::find_if(m_holes.begin(), m_holes.end(), [r](const Hole& h) { return h.id == r->id; });
        if (known == m_holes.end()) {
            Hole h;
            h.id = r->id;
            const Vec to_eye = unit(m_eye.at - at);
            for (std::size_t i = 0; i < kRays; ++i) {
                h.base[i] = any_way();
                h.ray[i] = unit(cross(h.base[i], to_eye), any_way());
                h.step[i] = m_random.between(0.0174532942f, 0.0523598790f) * m_slower;
            }
            m_holes.push_back(h);
            continue;
        }
        Hole& h = *known;
        h.here = true;
        if (r->state == Rift::State::Closing) {
            if (seen) closing(h, at);
            continue;
        }
        h.grown = std::min(h.grown + 0.005f, 0.75f);
        if (seen) open(h, at, world);
    }
    m_holes.erase(std::remove_if(m_holes.begin(), m_holes.end(), [](const Hole& h) { return !h.here; }), m_holes.end());
}

void Looks::open(Hole& h, Vec at, World& world) {
    h.lens_turn = wrapped(h.lens_turn + 0.0139626348f * m_slower);
    lens(h, at);
    const auto shrink = [](float& ring, float by) {
        ring -= by;
        if (ring <= 0.1f) ring = kSize * 2.25f;
    };
    shrink(h.first, 0.04f), shrink(h.second, 0.025f);
    h.turn = wrapped(h.turn + 0.052359879f * m_slower);
    ring(at, h.first, h.turn, 0.8f);
    ring(at, h.second, h.turn + 0.087266468f * m_slower, 0.8f);
    ring(at, kSize * 2.27f, -h.turn, 0.8f);
    ring(at, kSize * 2.27f, h.turn, 0.8f);
    rays(h, at, 0.03f, 0x2FFF2020, kSize * 0.08f, kSize * 3.0f);
    constexpr float kGlow = kSize * 1.3f;
    sprite(at, Art::Core, 0x4FFFFFFF, kGlow * 0.25f, 0.0f, any_angle());
    sprite(at, Art::Glow, 0x3FFF2040, kGlow * 0.3f, 0.01f, any_angle(), Quad::Blend::Third);
    sprite(at, Art::Core, 0x4FFFFFFF, kGlow * 0.27f, 0.0f, any_angle());
    sprite(at, Art::Glow, 0x3FFF2040, kGlow * 0.35f, 0.01f, any_angle());
    smoke(at, world);
}

void Looks::closing(Hole& h, Vec at) {
    h.first = std::max(h.first - 0.04f, 0.0f);
    h.second = std::max(h.second - 0.025f, 0.0f);
    h.turn = wrapped(h.turn + 0.052359879f * m_slower);
    ring(at, h.first, h.turn, 0.5f);
    ring(at, h.second, h.turn + 0.087266468f * m_slower, 0.5f);
    ring(at, h.radius, -h.turn, 0.8f);
    ring(at, h.radius, h.turn, 0.8f);
    h.radius = std::max(h.radius - 0.125f, 0.0f);
    rays(h, at, 0.0f, 0x1FFF2020, 0.08f, 3.0f);
    sprite(at, Art::Core, 0x4FFFFFFF, 0.25f, 0.0f, any_angle());
    sprite(at, Art::Glow, 0x3FFF2040, 0.3f, 0.01f, any_angle(), Quad::Blend::Third);
    sprite(at, Art::Core, 0x4FFFFFFF, 0.27f, 0.0f, any_angle());
    sprite(at, Art::Glow, 0x3FFF2040, 0.35f, 0.01f, any_angle());
}

// A dark puff that a hole at `at` draws in.
void Looks::suck(Vec from, Vec at, bool cover) {
    Flame f;
    f.at = from;
    f.velocity = unit(at - from, {}) * (kSize * 4.0f);
    f.ticks = m_random.whole(20, 25);
    f.colour = 0x404040;
    f.spin = static_cast<int>(m_random.either_way(2.0f, 5.0f));
    f.opacity = 0, f.opacity_end = 0x7F;
    f.size = kSize * 0.8f, f.size_end = m_random.between(0.2f, 0.3f);
    f.kind = 6;
    f.smoke = cover;
    f.picture = {kSmoke, 0};
    m_particles.add(f);
}

void Looks::smoke(Vec at, World& world) {
    for (int i = 0; i < 4; ++i) {
        const Vec out = any_way();
        Flame f;
        f.at = at + out * (kSize * m_random.between(1.0f, 2.2f));
        f.velocity = out * -(kSize * m_random.between(2.0f, 2.7f));
        f.ticks = m_random.whole(20, 25);
        f.colour = 0x804040;
        f.spin = static_cast<int>(m_random.either_way(2.0f, 5.0f));
        f.opacity = 0, f.opacity_end = 0x7F;
        f.size = kSize * 0.8f, f.size_end = kSize * m_random.between(0.3f, 0.5f);
        f.kind = 6;
        f.picture = {kSmoke, 0};
        m_particles.add(f);
    }
    // Off the ground below it, with a chip of it now and then.
    Contact ground;
    if (world.shot(at, at - m_eye.level_up * 5.0f, ground)) {
        const Vec up = unit(ground.normal, m_eye.level_up), from = ground.point + up * 0.05f;
        const Vec out = unit(cross(m_eye.at - at, up)) * (kSize * m_random.between(2.0f, 3.0f));
        for (int i = 0; i < 5; ++i) {
            const Vec place = from + turned(out, up, any_angle());
            suck(place, at, i == 3);
            if (i != 3 || m_random.coin()) continue;
            Flame f;
            f.at = place;
            f.velocity = unit(at - place, {}) * 6.5f;
            f.ticks = m_random.whole(15, 20);
            f.colour = m_random.whole(0, 2) != 0 ? 0x263438 : 0x273538;
            f.spin = -2;
            f.opacity = f.opacity_end = 0x7F;
            f.size = f.size_end = m_random.between(0.06f, 0.13f);
            f.gravity = 0.00433333358f;
            f.smoke = true;
            f.picture = {kChip, m_random.whole(10, 12), false};
            m_particles.add(f);
        }
    }
    // And from all around it as he sees it.
    const Vec middle = at + m_eye.forward * 0.95f, out = m_eye.up * (kSize * m_random.between(2.0f, 3.0f));
    for (int i = 0; i < 5; ++i) suck(middle + turned(out, m_eye.forward, any_angle()), at, i == 3);
}

void Looks::swallowed(Vec at) {
    for (int i = 0; i < 3; ++i) {
        Flame f;
        f.at = at;
        f.ticks = 20;
        f.colour = 0x204080;
        f.spin = 5;
        f.opacity = 0, f.opacity_end = 0x7F;
        f.size = kSize * 3.5f, f.size_end = kSize * 0.2f;
        f.kind = 6;
        f.picture = {kGone, 0, false};
        m_particles.add(f);
    }
}

// ---- the gun ----

void Looks::flame_at_muzzle(Vec at, Vec ahead) {
    // From 2 ahead of the muzzle back to it.
    const Vec tip = at + ahead * 2.0f, back = ahead * -m_random.between(2.0f, 2.5f);
    const Vec across = unit(cross(m_eye.at - at, ahead)) * m_random.between(0.75f, 0.95f);
    Quad q;
    q.picture = static_cast<int>(Art::Flame);
    q.corners[0] = {tip - across, 0x7FFFFFFF, {0.0f, 0.0f}};
    q.corners[1] = {tip + across, 0x7FFFFFFF, {0.0f, 1.0f}};
    q.corners[2] = {tip + back - across, 0x7FFFFFFF, {1.0f, 0.0f}};
    q.corners[3] = {tip + back + across, 0x7FFFFFFF, {1.0f, 1.0f}};
    add(q);
}

void Looks::muzzle(Vec at, Vec ahead, Vec up, Vec aim) {
    flame_at_muzzle(at, ahead);
    flame_at_muzzle(at, ahead);
    sprite(at, Art::Star, 0x3F204090, 0.9f, 0.0f, any_angle());
    sprite(at, Art::Star, 0x3F204090, 0.9f, 0.0f, any_angle());
    sprite(at, Art::Glow, 0x3F204090, 0.9f, 0.08f, 0.0f);
    sprite(at, Art::Halo, 0x3F909090, 1.0f, 0.0f, m_random.between(30.0f, 60.0f) * kDegree);

    Vec from = at + ahead * 0.15f + up * 0.3f;
    for (int i = 0; i < 12; ++i) {
        const auto off = [&] { return m_random.either_way(0.0f, 0.3f); };
        Fade f;
        f.at = from + Vec{off(), off(), off()};
        f.ticks = m_random.whole(7, 12);
        f.colour = 0x808080;
        f.opacity = f.opacity_end = 0x7F;
        f.size = f.size_end = 0.4f;
        f.picture = {kSparkle, 1};
        m_particles.add(f);
        f.at = from;
        f.ticks = m_random.whole(7, 12);
        f.colour = 0x203080;
        f.opacity = f.opacity_end = 0x10;
        f.size = f.size_end = 2.25f;
        f.picture = {kSpark, 0};
        m_particles.add(f);
        from = from - up * (0.4f / 12.0f);
    }
    const Vec lean = turned(aim, unit(cross(m_eye.level_up, aim), {0.0f, 1.0f, 0.0f}), 0.34906584f);
    float angle = 0.0f;
    Vec way = lean;
    for (int i = 0; i < 25; ++i) {
        angle += m_random.between(0.0f, 0.62831855f);
        Streak s;
        s.tail = from, s.head = from + way * 0.75f;
        s.velocity = way * m_random.between(6.0f, 18.0f);
        s.colour = 0x507F7F7F, s.colour_end = 0x507F7FFF;
        m_particles.add(s);
        way = turned(lean, aim, angle);
    }
}

void Looks::gun_glow(Vec at, float glow) {
    const auto level = static_cast<std::uint32_t>(std::lround(std::clamp(glow, 0.0f, 255.0f)));
    sprite(at, Art::Glow, (0xFF000000u | level * 0x10101u) & 0x1EFF0040, 0.7f, 0.15f, 0.0f);
}

}  // namespace rac3::rift_inducer
