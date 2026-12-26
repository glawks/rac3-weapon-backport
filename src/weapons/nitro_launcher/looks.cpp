// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/nitro_launcher/looks.hpp"

#include <algorithm>
#include <cmath>
#include <tuple>
#include <utility>

namespace rac3::nitro_launcher {

namespace {
constexpr float kPi = 3.1415927f, kDegree = 0.017453292f;
constexpr float kSeen = 100.0f;     // units: nothing is drawn further off
constexpr float kNearest = 0.05f;   // units ahead of the eye
constexpr std::uint32_t kFull = 0x80;
// From 0x60 of opacity on the game's quads hide what is drawn behind them later.
constexpr float kHides = 0x5F / 128.0f;
constexpr Vec kUp = {0.0f, 0.0f, 1.0f};

// The six bands around a blast: how wide each is, and from which of the ball's latitudes to which.
struct BandShape {
    float radius, from, to;
};
constexpr std::array<BandShape, 6> kBands = {{{1.5f, 25.0f, 35.0f}, {1.7f, 10.0f, 20.0f}, {2.0f, -2.0f, 7.0f},
                                              {1.8f, -5.0f, -10.0f}, {1.7f, -12.0f, -18.0f}, {1.5f, 5.0f, 15.0f}}};
// How far each turns in a step, V4's and below and the Eruptor's own.
constexpr std::array<float, 6> kSlow = {0.122173049f, 0.209439516f, 0.296705961f, 0.331612557f, 0.279252678f, 0.209439516f};
constexpr std::array<float, 6> kFast = {0.296705961f, 0.383972436f, 0.471238881f, 0.506145477f, 0.453785598f, 0.383972436f};

constexpr std::array<std::size_t, kLevels> kMostArcs = {0, 8, 12, 16, 0};  // points of each, too

// `colour` with an opacity of the console's, 0 to 255.
std::uint32_t at_strength(std::uint32_t colour, int strength) {
    return (colour & 0xFFFFFF) | static_cast<std::uint32_t>(strength & 0xFF) << 24;
}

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
    m_disc_steps = bends([&](float r) { return around(picture(Art::DiscMask), r); });
    m_lens_steps = bends([&](float v) { return picture(Art::LensMask).opacity(0.5f, v); });
    m_pictures.push_back(shadow_picture());
    return m_pictures;
}

void Looks::begin(const Eye& eye, OnScreen on_screen) {
    m_eye = eye;
    m_on_screen = std::move(on_screen);
    m_quads.clear();
}

void Looks::clear() {
    m_quads.clear();
    m_lines.clear();
    m_arcs.clear();
}

Vec Looks::any_way() {
    const float z = m_random.between(-1.0f, 1.0f), a = any_angle(), flat = std::sqrt(std::max(0.0f, 1.0f - z * z));
    return {flat * std::cos(a), flat * std::sin(a), z};
}

bool Looks::in_sight(Vec at, float reach) const {
    return length(at - m_eye.at) < kSeen + reach && dot(at - m_eye.at, m_eye.forward) > -reach;
}

void Looks::add(const Quad& q) {
    bool seen = false;
    for (const Quad::Corner& c : q.corners) {
        if (dot(c.at - m_eye.at, m_eye.forward) < kNearest) return;
        seen = seen || (c.colour >> 24) != 0;
    }
    if (seen) m_quads.push_back(q);
}

// ---- what happens in a step ----

void Looks::burst(const Blast& b, Vec eye) {
    if (b.level == 0) return;
    for (int i = 0; i < 50; ++i) {
        Line l;
        l.head = b.at;
        if (!b.last()) {
            // particle_spawn_slowing_ray
            l.way = any_way();
            l.speed = m_random.between(1.0f / 3.0f, 0.416666687f);
            l.tail = l.head - l.way * 2.0f;
            l.width = 0.16f, l.first = 0.1f;
            l.life = l.left = m_random.whole(20, 35);
            l.fade = 20;
            l.colour = b.level >= 2 ? 0x804080FF : 0x80FF8040;
            l.tail_colour = l.colour & 0xFFFFFF;
        } else {
            // particle_spawn_streak
            l.kind = Line::Kind::Streaks;
            const float around = std::atan2(eye.y - b.at.y, eye.x - b.at.x) + m_random.either_way(0.0f, 2.268928f);
            const Vec velocity = Vec{std::cos(around) * m_random.between(18.0f, 27.0f), std::sin(around) * m_random.between(18.0f, 27.0f),
                                     m_random.between(0.0f, 14.0f)} * (1.0f / 60.0f);
            l.way = unit(velocity);
            l.speed = length(velocity);
            l.tail = l.head - l.way * 2.7f;
            l.width = 0.04f, l.last = 2.5f;
            l.tail_width = m_random.between(0.8f, 1.2f);
            l.life = l.left = 30;
            l.fade = m_random.whole(25, 35);
            l.colour = 0x3F8080FF, l.tail_colour = 0x008080FF;
        }
        m_lines.push_back(l);
    }
}

// particle_spawn_ray, which nitro_blast_smoke makes one of each step.
void Looks::burned(const Blast& b) {
    if (b.last()) return;
    Line l;
    l.kind = Line::Kind::Smokes;
    l.way = any_way();
    l.head = l.tail = b.at + l.way * m_random.between(0.0f, 0.025f);
    l.speed = 0.0125000011f;
    l.width = 5.0f * 0.013f;
    l.life = l.left = 20;
    l.fade = 5;
    l.colour = l.tail_colour = 0x64FF2020;
    m_lines.push_back(l);
}

void Looks::struck(const Cloud& c, Vec to) {
    if (m_arcs.size() >= kMostArcs[c.level]) return;
    const auto off = [&] { return m_random.between(-0.1f, 0.1f); };
    Arc a;
    a.level = c.level;
    a.start = a.tip = c.at + Vec{off(), off(), off()};
    a.to = to;
    for (float& v : a.angle) v = any_angle();
    for (float& v : a.turn) v = m_random.either_way(0.001f, 0.005f) * 100.0f;
    for (float& v : a.size) v = m_random.between(3.25f, 4.75f);
    m_arcs.push_back(a);
}

void Looks::step() {
    ++m_steps;
    m_scroll += 0.2f;
    if (m_scroll >= 7.0f) m_scroll -= 7.0f;
    const auto turn = [&](std::size_t i, float from, float to) { m_spin[i] = wrapped(m_spin[i] - m_random.between(from, to) * kDegree); };
    turn(0, 1.0f, 2.0f), turn(1, 1.0f, 3.0f), turn(2, 1.0f, 3.0f), turn(3, 2.0f, 4.0f), turn(4, 3.0f, 5.0f), turn(5, 1.0f, 4.0f);

    for (Line& l : m_lines) {
        if (--l.left <= 0) continue;
        if (l.kind == Line::Kind::Smokes) {
            l.head = l.head + l.way * l.speed;
            l.tail = l.head - l.way * (5.0f * 1.35f);
        } else {
            const bool slows = l.kind == Line::Kind::Slows;
            if (!slows) {
                l.speed -= 0.014f;
            } else if (l.left < 10) {
                l.speed -= 0.0694444478f;
            }
            l.head = l.head + unit(l.head - l.tail, l.way) * l.speed;
            l.tail = l.tail + unit(l.head - l.tail, l.way) * (l.speed * (slows ? 1.0f : 1.35f));
        }
        if (l.left < l.fade) {
            const int strength = static_cast<int>(static_cast<float>(l.left) / static_cast<float>(l.fade) * 127.0f);
            l.colour = at_strength(l.colour, strength), l.tail_colour = at_strength(l.tail_colour, strength);
        }
    }
    m_lines.erase(std::remove_if(m_lines.begin(), m_lines.end(), [](const Line& l) { return l.left <= 0; }), m_lines.end());

    for (Arc& a : m_arcs) {
        ++a.age;
        const bool out = a.age > 5;
        a.tip = a.start + (a.to - a.start) * std::min(static_cast<float>(a.age) / 5.0f, 1.0f);
        for (std::size_t i = 0; i < a.angle.size(); ++i) a.angle[i] = wrapped(a.angle[i] + a.turn[i] * (out ? 0.5f : 1.0f));
    }
    m_arcs.erase(std::remove_if(m_arcs.begin(), m_arcs.end(), [](const Arc& a) { return a.age >= 25; }), m_arcs.end());
}

// ---- pieces ----

// fx_billboard.
void Looks::sprite(Vec at, Art art, std::uint32_t colour, float half, float nearer, float angle, Quad::Blend blend) {
    const Facing f(at, m_eye.at, m_eye.up, angle);
    const Vec middle = at + f.front * nearer, side = f.side * half, up = f.up * half;
    Quad q;
    q.picture = static_cast<int>(art), q.blend = blend;
    q.corners[0] = {middle - side + up, colour, {0.0f, 0.0f}};
    q.corners[1] = {middle - side - up, colour, {0.0f, 1.0f}};
    q.corners[2] = {middle + side + up, colour, {1.0f, 0.0f}};
    q.corners[3] = {middle + side - up, colour, {1.0f, 1.0f}};
    add(q);
}

// fx_masked_disc: a turning picture under a round mask.
void Looks::disc(Vec at, std::uint32_t colour, float radius, float roll, float angle, float nearer, Quad::Blend blend) {
    constexpr int kSides = 16;
    if (radius <= 0.0f) return;
    const Facing f(at, m_eye.at, m_eye.up, roll);
    const float c = std::cos(angle), s = std::sin(angle);
    const auto corner = [&](int i, float r) {
        const float a = static_cast<float>(i % kSides) * 2.0f * kPi / kSides, y = r * std::cos(a), z = r * std::sin(a);
        const float mask = picture(Art::DiscMask).opacity(0.5f + y * 0.5f, 0.5f + z * 0.5f);
        return Quad::Corner{at + f.front * nearer + f.side * (y * radius) + f.up * (z * radius), with_opacity(colour, mask),
                            {0.5f + (y * c - z * s) * 0.5f, 0.5f + (z * c + y * s) * 0.5f}};
    };
    Quad q;
    q.picture = static_cast<int>(Art::Disc), q.blend = blend;
    for (std::size_t r = 0; r + 1 < m_disc_steps.size(); ++r) {
        for (int i = 0; i < kSides; ++i) {
            q.corners = {corner(i, m_disc_steps[r]), corner(i + 1, m_disc_steps[r]), corner(i, m_disc_steps[r + 1]),
                         corner(i + 1, m_disc_steps[r + 1])};
            add(q);
        }
    }
}

// eruptor_magnify_quad: the level behind it, drawn larger or smaller, under a ring.
void Looks::ring(Vec at, float size, float angle, float stretch) {
    constexpr int kSides = 20;
    if (size <= 0.0f) return;
    const Facing f(at, m_eye.at, m_eye.level_up, angle);
    const Vec middle = at;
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

// What bends the level behind a blast that gathers, for an eye that is not close: 32 wedges, whose middle shows what is
// nearer to their rims.
void Looks::lens(const Blast& b, Vec at) {
    constexpr int kWedges = 32;
    if (length(at - m_eye.at) <= 6.0f) return;
    const float bent = (1.0f - std::cos(b.pull * kPi)) * 0.5f * 0.6f;
    // It stands flat between the blast and the eye.
    const Vec nearer = unit(m_eye.at - at) * (b.pull + 2.0f);
    const Vec side = unit(cross(m_eye.level_up, nearer), {0.0f, 1.0f, 0.0f}), wide = side * (b.pull + 2.0f);
    const Vec tall = unit(cross(wide, nearer)) * (b.pull + 1.0f);
    const Vec middle = at - side * 0.5f + nearer;
    const auto ahead = [&](Vec p) { return dot(p - m_eye.at, m_eye.forward) >= kNearest; };
    if (!ahead(middle)) return;
    const Uv apex = m_on_screen(middle);
    const auto rim = [&](int i) {
        const float a = b.lens_turn + static_cast<float>(i % kWedges) * 2.0f * kPi / kWedges;
        return middle + wide * std::cos(a) + tall * std::sin(a);
    };
    Quad q;
    q.blend = Quad::Blend::Cover, q.hides = false;
    const EffectPicture& mask = picture(Art::LensMask);
    for (int i = 0; i < kWedges; ++i) {
        const Vec from = rim(i), to = rim(i + 1);
        if (!ahead(from) || !ahead(to)) continue;
        const Uv a = m_on_screen(from), c = m_on_screen(to);
        const Uv pull = {((a.u + c.u) * 0.5f - apex.u) * bent, ((a.v + c.v) * 0.5f - apex.v) * bent};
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

// ---- the blasts ----

void Looks::gather(const Blast& b, Vec at) {
    const float size = b.scale * (b.last() ? 1.0f : 2.0f);
    std::uint32_t dark = 0x7F400505, darker = 0x7F200505;
    if (b.level == 2) {
        dark = 0x7F050510, darker = 0x7F050520;
    } else if (b.level == 3) {
        dark = 0x7F050540, darker = 0x7F050520;
    }
    // RAC3 has it last, over a copy of the picture that has the swirls. The copy here is from before them.
    if (!b.last()) lens(b, at);
    const Quad::Blend cover = Quad::Blend::Cover;
    if (size > 0.0f) {
        for (const auto& [art, way] : {std::pair{Art::SwirlFirst, 1.0f}, std::pair{Art::SwirlSecond, -1.0f}}) {
            sprite(at, art, dark, size * 1.2f, 0.01f, way * m_spin[4], cover);
            sprite(at, art, darker, size * 1.1f, 0.01f, -way * m_spin[5], cover);
            sprite(at, art, dark, size * 0.9f, 0.01f, way * m_spin[3], cover);
            sprite(at, art, darker, size, 0.01f, -way * m_spin[3], cover);
        }
    }
    // nitro_blast_implosion_draw asks for three discs of light here as well, by a blend with the opacity already
    // in the picture. In RAC3 as OpenRAC runs it none of them is to be seen, so they are left out.
    if (!b.last()) return;
    disc(at, 0x353200FF, size * 1.4f, m_spin[0], -m_spin[3], 0.0f, cover);
    disc(at, 0x35204080, size * 1.4f, -m_spin[1], m_spin[4], 0.05f, cover);
    disc(at, 0x3520207F, size * 1.4f, m_spin[2], -m_spin[5], 0.1f, cover);
    ring(at, size * 2.1f, m_spin[4], 0.8f);
    ring(at, size * 2.1f, -m_spin[4], 0.8f);
    bands(b, Art::GatherBand, at_strength(0x204080, b.burns * 6), size, 180.0f, kFast);
    bands(b, Art::OuterBand, at_strength(0x108080, b.burns * 7), size, 90.0f, kSlow);
}

void Looks::grow(const Blast& b, Vec at) {
    const Quad::Blend cover = Quad::Blend::Cover;
    const auto strong = [&](std::uint32_t colour, int times) { return at_strength(colour, b.burns * times); };
    if (b.bands > 0.0f) sprite(at, Art::SwirlFourth, strong(0x200505, 4), b.bands * 1.2f, 0.01f, m_spin[4], cover);
    if (b.scale > 0.0f) {
        sprite(at, Art::SwirlFourth, strong(0xFF0032, 4), b.scale * 0.5f, 0.01f, -m_spin[3], cover);
        sprite(at, Art::SwirlFourth, strong(0x300505, 4), b.scale * 0.2f, 0.01f, m_spin[3], cover);
        sprite(at, Art::SwirlThird, 0x2F204080, b.scale * 0.6f, 0.01f, m_spin[4], cover);
        sprite(at, Art::Glow, strong(0x2040FF, 7), b.scale * 3.0f, 0.01f, m_spin[0]);
        sprite(at, Art::Glow, strong(0x2040FF, 7), b.scale * 3.0f, 0.01f, m_spin[1]);
    }
    bands(b, Art::GatherBand, strong(0x204080, 6), b.bands * 0.4f, 180.0f, kFast);
}

// Parts of six bands around a ball that leans away from the hero, 20 pieces each.
void Looks::bands(const Blast& b, Art art, std::uint32_t colour, float radius, float span, const std::array<float, 6>& turns) {
    constexpr int kPieces = 20;
    if (radius <= 0.0f) return;
    const Vec from = b.at - m_eye.hero;
    const float heading = std::atan2(from.y, from.x), lean = std::atan2(from.z, std::hypot(from.x, from.y)) - 0.34906584f;
    const Vec y = {-std::sin(heading), std::cos(heading), 0.0f};
    const Vec x = {std::cos(heading) * std::cos(lean), std::sin(heading) * std::cos(lean), -std::sin(lean)}, z = cross(x, y);
    Quad q;
    q.picture = static_cast<int>(art);
    for (std::size_t i = 0; i < kBands.size(); ++i) {
        const float start = m_bands[i] + turns[i] * static_cast<float>(m_steps % 100000);
        const auto corner = [&](int piece, float latitude, float v) {
            const float part = static_cast<float>(piece) / kPieces, a = start + part * span * kDegree, up = latitude * kDegree;
            const Vec out = x * (std::cos(up) * std::cos(a)) + y * (std::cos(up) * std::sin(a)) + z * std::sin(up);
            return Quad::Corner{b.at + out * (radius * kBands[i].radius), colour, {part, v}};
        };
        for (int p = 0; p < kPieces; ++p) {
            q.corners = {corner(p, kBands[i].from, 0.0f), corner(p, kBands[i].to, 1.0f), corner(p + 1, kBands[i].from, 0.0f),
                         corner(p + 1, kBands[i].to, 1.0f)};
            add(q);
        }
    }
}

// Two flat rings on the ground, one inside the other: a mesh of 64 pieces, as it stands in RAC3's data.
void Looks::domes(const Blast& b) {
    constexpr int kSides = 16, kRings = 4;
    const std::uint32_t colour = at_strength(b.level >= 2 ? 0x204080 : 0x300505, b.ring_opacity);
    const Vec up = m_eye.level_up, front = m_eye.hero_forward, side = cross(up, front), middle = b.ground + up * 0.25f;
    Quad q;
    q.picture = static_cast<int>(Art::Bolt), q.blend = Quad::Blend::Cover;
    for (const auto& [wide, high] : {std::pair{2.0f, 0.25f}, std::pair{1.0f, 0.125f}}) {
        const auto corner = [&, wide = wide, high = high](int i, int k) {
            const float a = static_cast<float>(i + 1) * kPi / 8.0f, round = (90.0f - 45.0f * static_cast<float>(k)) * kDegree;
            const float out = (0.40625f + 0.0625f * std::cos(round)) * b.ring * wide, lift = 0.0625f * std::sin(round) * b.ring * high;
            return Quad::Corner{middle + front * (std::cos(a) * out) + side * (std::sin(a) * out) + up * lift, colour,
                                {static_cast<float>(i) / kSides, 0.75f - 0.125f * static_cast<float>(k)}};
        };
        for (int k = 0; k < kRings; ++k) {
            for (int i = 0; i < kSides; ++i) {
                q.corners = {corner(i, k), corner(i + 1, k), corner(i, k + 1), corner(i + 1, k + 1)};
                add(q);
            }
        }
    }
}

// fx_ring_fan, five steps ahead of the blast on the charge's way and open to the front.
void Looks::light_dome(const Blast& b, Vec at) {
    constexpr int kSides = 10, kRings = 4;
    const Vec v = b.velocity, middle = at + v * 5.0f;
    const float heading = std::atan2(v.y, v.x), rise = std::atan2(v.z, std::hypot(v.x, v.y));
    const Vec x = Vec{-std::sin(rise) * std::cos(heading), -std::sin(rise) * std::sin(heading), std::cos(rise)} * b.intro_wide;
    const Vec y = Vec{-std::sin(heading), std::cos(heading), 0.0f} * b.intro_high;
    const Vec z = unit(v, kUp) * -1.0f;
    const auto corner = [&](int i, int ring) {
        const float a = static_cast<float>(i % kSides) * 2.0f * kPi / kSides, down = static_cast<float>(ring) * kPi / 10.0f;
        const float left = 1.0f - static_cast<float>(ring) / kRings;
        const auto part = [&](std::uint32_t c) { return static_cast<std::uint32_t>(std::lround(static_cast<float>(c) * left)); };
        const std::uint32_t colour = part(0x80) << 16 | part(0x80) << 8 | part(0xFF);
        return Quad::Corner{middle + x * (std::sin(down) * std::cos(a)) + y * (std::sin(down) * std::sin(a)) + z * std::cos(down),
                            at_strength(colour, b.ring_opacity * 3),
                            {static_cast<float>(i & 1), std::fmod(m_scroll, 1.0f) + 7.0f - static_cast<float>(ring)}};
    };
    Quad q;
    q.picture = static_cast<int>(Art::Fan);
    for (int ring = 0; ring < kRings; ++ring) {
        for (int i = 0; i < kSides; ++i) {
            q.corners = {corner(i, ring), corner(i + 1, ring), corner(i, ring + 1), corner(i + 1, ring + 1)};
            add(q);
        }
    }
}

// nitro_blast_ring_strip with ribbon_strip_draw: a band through 20 points that jitter, and a glow over each piece.
void Looks::fire_ring(const Blast& b) {
    constexpr std::size_t kPoints = 20;
    const Vec up = m_eye.level_up, middle = b.ground + up * 0.75f;
    const float radius = (1.0f - b.shrink) * 10.0f + 0.05f, jitter = (1.0f - b.shrink) * 0.5f;
    std::array<Vec, kPoints> at;
    for (std::size_t i = 0; i < kPoints; ++i) {
        const auto off = [&] { return m_random.between(-jitter, jitter); };
        at[i] = middle + turned(m_eye.hero_forward, up, static_cast<float>(i) * kPi / 10.0f) * radius + Vec{off(), off(), off()};
    }
    const std::uint32_t core = at_strength(0x7F7F7F, b.burns * 5);
    const std::uint32_t glow = at_strength(b.level == 2 ? 0x204080 : b.level == 3 ? 0x10107F : 0x7F2020, b.burns * 5);
    const auto across = [&](std::size_t i) { return unit(cross(at[i + 1] - at[i], at[i] - m_eye.at)); };
    Quad q;
    q.picture = static_cast<int>(Art::FireCore);
    for (std::size_t i = 0; i + 2 < kPoints; ++i) {
        const Vec side = across(i) * 0.4f, next = across(i + 1) * 0.4f;
        const std::uint32_t near = i == 0 ? core & 0xFFFFFF : core, far = i + 3 == kPoints ? core & 0xFFFFFF : core;
        q.corners = {{{at[i] + side, near, {0.0f, 0.0f}}, {at[i] - side, near, {0.0f, 1.0f}},
                      {at[i + 1] + next, far, {1.0f, 0.0f}}, {at[i + 1] - next, far, {1.0f, 1.0f}}}};
        add(q);
    }
    q.picture = static_cast<int>(Art::FireGlow);
    for (std::size_t i = 0; i + 1 < kPoints; ++i) {
        const Vec more = (at[i + 1] - at[i]) * 0.2f, from = at[i] - more, to = at[i + 1] + more, side = across(i) * 0.9f;
        const std::uint32_t near = i == 0 ? glow & 0xFFFFFF : glow, far = i + 2 == kPoints ? glow & 0xFFFFFF : glow;
        q.corners = {{{from + side, near, {0.0f, 0.0f}}, {from - side, near, {0.0f, 1.0f}},
                      {to + side, far, {1.0f, 0.0f}}, {to - side, far, {1.0f, 1.0f}}}};
        add(q);
    }
}

// ---- the acid cloud ----

void Looks::cloud(const Cloud& c) {
    const int age = 30 - c.left, strength = 96 - 6 * age;
    if (strength <= 0) return;
    const float half = 0.005f + 0.3f * static_cast<float>(age);
    const std::uint32_t colour = c.level == 1 ? 0xFF0032 : c.level == 2 ? 0x204080 : 0x1040FF;
    sprite(c.at, Art::CloudCore, at_strength(colour, strength + 20), half, 0.5f, any_angle());
    sprite(c.at, Art::Flash, at_strength(colour, strength), half, 0.5f, any_angle());
    sprite(c.at, Art::Flash, at_strength(colour, strength), half * 1.5f, 0.5f, any_angle());
}

// nitro_acid_arc_draw and arc_ribbon_draw: a curve that keeps bending, jittering anew each time.
void Looks::arc(const Arc& a) {
    const std::size_t count = kMostArcs[a.level];
    const auto axis = [&](std::size_t which) {
        const float* const v = &a.angle[which * 3];
        return Vec{std::cos(v[0]), std::sin(v[1]), -std::sin(v[2])} * a.size[which];
    };
    const Vec first = axis(0), second = axis(1);
    const Vec cubic = second - first, square = first - cubic, line = a.tip - a.start - first;
    std::vector<Vec> at(count);
    for (std::size_t i = 0; i < count; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(count - 1);
        at[i] = a.start + ((cubic * t + square) * t + line) * t + any_way() * 0.075f;
    }
    const bool out = a.age >= 5;
    const int bright = 25 - a.age >= 10 ? m_random.whole(64, 128) : m_random.whole(0, 64);
    const std::uint32_t own = a.level == 1   ? static_cast<std::uint32_t>(m_random.whole(0xB4, 0xFF)) << 16
                              : a.level == 2 ? 0x0A4000u | static_cast<std::uint32_t>(m_random.whole(200, 255))
                                             : 0x0000FFu;
    Quad q;
    q.picture = static_cast<int>(Art::Bolt);
    const auto across = [&](std::size_t i) {
        const std::size_t from = std::min(i, count - 2);
        return unit(cross(m_eye.at - at[i], at[from + 1] - at[from]));
    };
    for (const auto& [half, colour, step] : {std::tuple{0.04f, at_strength(0x7F7F7F, bright), 1.0f},
                                             std::tuple{0.16f, at_strength(own, bright / 3), 0.33f}}) {
        Vec side = across(0) * half;
        for (std::size_t i = 0; i + 1 < count; ++i) {
            const Vec next = across(i + 1) * half;
            const float u = step * static_cast<float>(i % 3);
            q.corners = {{{at[i] + side, colour, {u, 0.0f}}, {at[i] - side, colour, {u, 1.0f}},
                          {at[i + 1] + next, colour, {u + step, 0.0f}}, {at[i + 1] - next, colour, {u + step, 1.0f}}}};
            add(q);
            side = next;
        }
    }
    if (!out) return;
    const std::uint32_t tip = a.level == 1 ? 0x7F0000 : a.level == 2 ? 0x204080 : 0x00007F;
    const std::uint32_t weak = a.level == 1 ? 0x3F0000 : a.level == 2 ? 0x102040 : 0x00003F;
    sprite(at.back(), Art::Glow, 0x3F000000 | tip, m_random.between(0.625f, 1.25f), 1.25f, any_angle());
    sprite(at.back(), Art::Glow, 0x5F7F7F7F, m_random.between(0.31f, 0.625f), 1.24f, any_angle());
    sprite(at.back(), Art::Halo, 0x10000000 | weak, m_random.between(0.75f, 1.75f), 1.23f, any_angle());
}

// ---- the rest ----

// enemy_bullet_draw
void Looks::fragment(const Fragment& f, float ahead) {
    const Vec at = f.at + f.velocity * ahead, way = unit(f.velocity);
    sprite(at, Art::Glow, 0x207F7F7F, 0.18f, 0.0f, f.spin);
    sprite(at, Art::Glow, 0x207F7F7F, 0.18f, 0.0f, -f.spin);
    sprite(at, Art::Spark, 0x507F7F7F, 0.05f, 0.0f, 0.0f);
    if (f.flown <= 0.5f) return;
    const Vec from = at - way * 1.25f, to = from + way * m_random.between(1.333f, 1.5f);
    const Vec side = unit(cross(way, m_eye.at - at)) * m_random.between(0.14f, 0.22f);
    Quad q;
    q.picture = static_cast<int>(Art::OuterBand);
    q.corners = {{{from + side, 0x7FFFFFFF, {0.0f, 0.0f}}, {from - side, 0x7FFFFFFF, {0.0f, 1.0f}},
                  {to + side, 0x7FFFFFFF, {1.0f, 0.0f}}, {to - side, 0x7FFFFFFF, {1.0f, 1.0f}}}};
    add(q);
}

// throw_landing_draw: two squares on the ground, one turning each way.
void Looks::landing(Vec at, Vec normal) {
    const Vec up = unit(normal, kUp);
    const Vec flat = unit(cross(up, std::fabs(up.x) < 0.9f ? Vec{1.0f, 0.0f, 0.0f} : Vec{0.0f, 1.0f, 0.0f}));
    const float angle = static_cast<float>(m_steps % 180) * kPi / 90.0f;
    const auto square = [&](Art art, std::uint32_t colour, float turn) {
        const Vec x = turned(flat, up, turn), y = cross(up, x);
        Quad q;
        q.picture = static_cast<int>(art), q.blend = Quad::Blend::Cover;
        q.corners = {{{at - x + y, colour, {0.0f, 0.0f}}, {at - x - y, colour, {0.0f, 1.0f}},
                      {at + x + y, colour, {1.0f, 0.0f}}, {at + x - y, colour, {1.0f, 1.0f}}}};
        add(q);
    };
    square(Art::MarkFirst, 0x70F0F0B0, angle);
    square(Art::MarkSecond, 0x50F0F0B0, -angle);
}

void Looks::shadow(Vec at, Vec ground, Vec normal) {
    if (!in_sight(ground, 1.0f)) return;
    const Vec up = unit(normal, kUp), middle = ground + m_eye.level_up * 0.025f;
    const float half = 0.75f * std::max(0.25f, (8.0f - length(at - ground)) / 8.0f);
    const Vec x = unit(cross(up, std::fabs(up.x) < 0.9f ? Vec{1.0f, 0.0f, 0.0f} : Vec{0.0f, 1.0f, 0.0f})) * half, y = cross(up, x);
    constexpr std::uint32_t kDark = 0x38000000;  // as dark as it is in a film of RAC3
    Quad q;
    q.picture = static_cast<int>(kArts), q.blend = Quad::Blend::Cover;
    q.corners = {{{middle - x + y, kDark, {0.0f, 0.0f}}, {middle - x - y, kDark, {0.0f, 1.0f}},
                  {middle + x + y, kDark, {1.0f, 0.0f}}, {middle + x - y, kDark, {1.0f, 1.0f}}}};
    add(q);
}

void Looks::draw(const Charges& charges, float ahead) {
    for (const Blast& b : charges.blasts()) {
        if (!in_sight(b.at, 12.0f)) continue;
        if (b.phase == Blast::Phase::Gathers) {
            gather(b, b.at);
        } else if (b.phase == Blast::Phase::Burns && b.burns > 0) {
            domes(b);
            if (b.last()) {
                grow(b, b.at);
            } else {
                if (b.level > 0) bands(b, Art::Band, at_strength(0x608070, b.burns * 14), b.bands * 0.2f, 180.0f, kSlow);
                fire_ring(b);
            }
        } else if (b.last() && b.left == 90) {
            grow(b, b.at);  // the one step it breaks out in
        }
        if (b.intro > 0) light_dome(b, b.at);
    }
    for (const Cloud& c : charges.clouds()) {
        if (in_sight(c.at, 5.0f)) cloud(c);
    }
    for (const Arc& a : m_arcs) {
        if (in_sight(a.start, 5.0f)) arc(a);
    }
    for (const Line& l : m_lines) {
        if (!in_sight(l.head, 3.0f)) continue;
        const float part = static_cast<float>(l.left) / static_cast<float>(l.life), half = l.width * (l.last + (l.first - l.last) * part);
        const Vec side = unit(cross(l.head - l.tail, m_eye.at - l.head));
        Quad q;
        q.picture = static_cast<int>(l.kind == Line::Kind::Slows ? Art::SlowRay : l.kind == Line::Kind::Streaks ? Art::Streak : Art::SmokeRay);
        q.corners = {{{l.tail + side * (half * l.tail_width), l.tail_colour, {0.0f, 0.0f}},
                      {l.tail - side * (half * l.tail_width), l.tail_colour, {0.0f, 1.0f}},
                      {l.head + side * half, l.colour, {1.0f, 0.0f}}, {l.head - side * half, l.colour, {1.0f, 1.0f}}}};
        add(q);
    }
    for (const Fragment& f : charges.fragments()) {
        if (in_sight(f.at, 2.0f)) fragment(f, ahead);
    }
}

}  // namespace rac3::nitro_launcher
