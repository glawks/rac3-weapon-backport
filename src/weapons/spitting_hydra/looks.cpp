// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/spitting_hydra/looks.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace rac3::spitting_hydra {

namespace {
constexpr float kPi = 3.1415927f;
constexpr float kNearest = 0.05f;  // units ahead of the eye
constexpr float kGlowHalf = 0.70710678f;  // half a glow's side, of its size: its corners are that far out
constexpr std::uint32_t kCore = 0x7F7F7F, kGlow = 0xFF2020;  // 0xBBGGRR: white, and blue

std::uint32_t with_strength(std::uint32_t colour, int strength) {
    return (colour & 0xFFFFFF) | static_cast<std::uint32_t>(std::clamp(strength, 0, 255)) << 24;
}
}  // namespace

void Looks::clear() {
    m_quads.clear();
    m_glows.clear();
    m_rays.clear();
}

void Looks::add(const Quad& q) {
    for (const Quad::Corner& c : q.corners) {
        if (dot(c.at - m_eye.at, m_eye.forward) < kNearest) return;
    }
    m_quads.push_back(q);
}

void Looks::tick(const Storm& storm, bool in_hand, const Eye& eye) {
    m_eye = eye;
    m_quads.clear();
    for (Ray& r : m_rays) r.at = r.at + r.velocity, --r.ticks;
    m_rays.erase(std::remove_if(m_rays.begin(), m_rays.end(), [](const Ray& r) { return r.ticks <= 0; }), m_rays.end());
    for (Glow& g : m_glows) g.size += m_pal ? 600.0f / 210000.0f : 500.0f / 210000.0f, --g.ticks;
    m_glows.erase(std::remove_if(m_glows.begin(), m_glows.end(), [](const Glow& g) { return g.ticks <= 0; }), m_glows.end());
    if (in_hand && storm.glow() > 0.0f) muzzle(storm.stance().muzzle, storm.glow());
    glows();
    rays();
    if (!in_hand) return;

    if (storm.charging()) {
        const int strength = storm.charge() / 2;
        if (storm.charge() >= 5) {
            for (const auto& points : storm.charge_arcs()) {
                const float half = m_random.between(0.025f, 0.03f);
                strip(points, points.size() - 1, strength, half, m_random.between(1.5f, 2.5f));
            }
        }
        for (const Feeler& f : storm.feelers()) {
            const float half = m_random.between(0.015f, 0.02f);
            strip(f.points, f.shown, strength, half, m_random.between(1.2f, 1.8f));
            if (!f.touches) continue;
            // Paler at V5.
            const bool last = storm.last();
            const auto turn = [&] { return m_random.between(-kPi, kPi); };
            sprite(f.at, Art::Flash, last ? 0x3F202020 : 0x3FFF1010, m_random.between(0.125f, 0.25f) * 1.5f, 0.2f, turn(), Quad::Blend::Add, true);
            sprite(f.at, Art::Flash, last ? 0x5F50507F : 0x5F505050, m_random.between(0.0625f, 0.125f) * 1.5f, 0.2f, turn(), Quad::Blend::Add, true);
            sprite(f.at, Art::Halo, last ? 0x20404040 : 0x20FF1010, m_random.between(0.15f, 0.35f) * 1.5f, 0.2f, 0.0f, Quad::Blend::Add, true);
        }
        m_turn = std::remainder(m_turn + 2.0f * kDegree, 2.0f * kPi);
        for (const Vec at : storm.marks()) mark(at, storm.full());
    }
    if (!storm.firing()) return;
    for (const Arc& a : storm.arcs()) {
        const float half = m_random.between(0.05f, 0.06f);
        strip(a.points, a.shown, 79, half, m_random.between(3.0f, 5.0f));
    }
    // Two rings of light that grow out of the muzzle.
    const int drawn = storm.since_shot() - 1, strength = 90 - 6 * drawn;
    if (strength > 0) {
        const float half = 0.01f + 0.35f * static_cast<float>(drawn);
        for (const float size : {half, half * 2.0f}) {
            sprite(storm.stance().muzzle, Art::Ring, with_strength(0xC82032, strength), size, 0.08f, 0.0f, Quad::Blend::Add, true);
        }
    }
}

// Each piece twice, both facing the eye: a white core, and a wider and weaker glow with a third of the picture.
template <std::size_t N>
void Looks::strip(const std::array<Vec, N>& points, std::size_t pieces, int strength, float half, float wider) {
    if (pieces == 0 || strength <= 0) return;
    // RAC3 looks past the last point for the way there, which is another arc's.
    const auto across = [&](std::size_t i) {
        const std::size_t from = i + 1 < N ? i : N - 2;
        return unit(cross(m_eye.at - points[i], points[from + 1] - points[from]), {0.0f, 0.0f, 1.0f});
    };
    Vec side = across(0);
    for (std::size_t i = 0; i < pieces; ++i) {
        const Vec next = across(i + 1);
        const auto piece = [&](float wide, std::uint32_t colour, float from, float to) {
            Quad q;
            q.picture = static_cast<int>(Art::Band);
            q.corners = {{{points[i] + side * wide, colour, {from, 0.0f}}, {points[i] - side * wide, colour, {from, 1.0f}},
                          {points[i + 1] + next * wide, colour, {to, 0.0f}}, {points[i + 1] - next * wide, colour, {to, 1.0f}}}};
            add(q);
        };
        piece(half, with_strength(kCore, strength), 0.0f, 1.0f);
        const float u = std::fmod(static_cast<float>(i) * 0.33f, 1.0f);
        piece(half * wider, with_strength(kGlow, strength / 3), u, u + 0.33f);
        side = next;
    }
}

// fx_billboard: a square that faces the eye, `nearer` to it.
void Looks::sprite(Vec at, Art art, std::uint32_t colour, float half, float nearer, float angle, Quad::Blend blend, bool hides) {
    const Vec front = unit(m_eye.at - at), flat = unit(cross(front, m_eye.up), {0.0f, 1.0f, 0.0f});
    const Vec side = turned(flat, front, angle) * half, up = cross(side, front);
    const Vec middle = at + front * nearer;
    Quad q;
    q.picture = static_cast<int>(art), q.blend = blend, q.hides = hides;
    q.corners = {{{middle - side + up, colour, {0.0f, 0.0f}}, {middle - side - up, colour, {0.0f, 1.0f}},
                  {middle + side + up, colour, {1.0f, 0.0f}}, {middle + side - up, colour, {1.0f, 1.0f}}}};
    add(q);
}

// Smaller further off, green, and red once it holds as many targets as it can. RAC3 draws them over all else:
// here they stand a unit before the target, so that it does not hide its own.
void Looks::mark(Vec at, bool full) {
    const Vec to_eye = m_eye.at - at;
    const float distance = length(to_eye);
    if (dot(unit(to_eye), m_eye.forward) > -0.5f) return;
    const float ahead = std::min(1.0f, distance * 0.5f);
    const float size = std::fabs(0.9f - distance / 150.0f * 0.65f) * (1.0f - ahead / std::max(distance, 1e-3f));
    sprite(at, Art::Mark, full ? 0x7F2040FF : 0x7F40FF40, size, ahead, -m_turn, Quad::Blend::Cover, false);
}

// hydra_muzzle_glows and hydra_glare_spawn.
void Looks::muzzle(Vec at, float charge) {
    Glow g;
    g.ticks = life();
    if (m_random.coin()) {
        g.at = at, g.art = Art::Disc, g.colour = 0x904020, g.opacity = 6, g.size = charge * 6.0f;
        g.angle = m_random.between(-kPi, kPi), g.blend = Quad::Blend::Add;
        m_glows.push_back(g);
    }
    if (m_random.coin()) {
        const auto off = [&] { return m_random.either_way(0.0f, 0.04f); };
        g.at = at + Vec{off(), off(), off()}, g.art = Art::Cloud, g.colour = 0x804020, g.opacity = 0x7F, g.size = charge * 2.4f;
        g.angle = m_random.between(-kPi, kPi), g.blend = m_random.coin() ? Quad::Blend::Add : Quad::Blend::Cover;
        m_glows.push_back(g);
    }
    if (charge < 0.45f) return;
    const float z = m_random.between(-1.0f, 1.0f), a = m_random.between(-kPi, kPi), flat = std::sqrt(std::max(0.0f, 1.0f - z * z));
    const Vec way = {flat * std::cos(a), flat * std::sin(a), z};
    m_rays.push_back({at + way * m_random.between(0.025f, 0.15f), way * (m_pal ? -0.015f : -0.0125f), life()});
}

// particle_update_ember: they stay, grow a little and fade. Flat to the screen, as all such particles are.
// Two things are not in RAC3's readable code (particle_draw_all) and were measured in a picture of the charge
// there: how large a particle's size makes it, and that those which cover come after those which add light.
void Looks::glows() {
    const Vec right = unit(cross(m_eye.forward, m_eye.up), {0.0f, 1.0f, 0.0f});
    std::stable_partition(m_glows.begin(), m_glows.end(), [](const Glow& g) { return g.blend == Quad::Blend::Add; });
    for (const Glow& g : m_glows) {
        const std::uint32_t colour = with_strength(g.colour, g.opacity * g.ticks / life());
        const Vec side = turned(right, m_eye.forward, g.angle) * (g.size * kGlowHalf), up = cross(side, m_eye.forward);
        Quad q;
        q.picture = static_cast<int>(g.art), q.blend = g.blend, q.hides = false;
        q.corners = {{{g.at - side + up, colour, {0.0f, 0.0f}}, {g.at - side - up, colour, {0.0f, 1.0f}},
                      {g.at + side + up, colour, {1.0f, 0.0f}}, {g.at + side - up, colour, {1.0f, 1.0f}}}};
        add(q);
    }
}

// particle_update_ray: a thin line from its head, near the muzzle, out to a red tip.
void Looks::rays() {
    for (const Ray& r : m_rays) {
        const Vec tip = r.at - unit(r.velocity) * 1.35f;
        const Vec side = unit(cross(m_eye.at - r.at, r.at - tip), {0.0f, 0.0f, 1.0f}) * 0.013f;
        // NTSC-U's fade in their last three ticks, PAL's do not.
        const std::uint32_t colour = with_strength(0xFFFFFF, !m_pal && r.ticks < 3 ? r.ticks * 127 / 3 : 0x64);
        Quad q;
        q.picture = static_cast<int>(Art::Ray), q.hides = false;
        q.corners = {{{r.at - side, colour, {0.0f, 0.0f}}, {tip - side, colour, {0.0f, 1.0f}},
                      {r.at + side, colour, {1.0f, 0.0f}}, {tip + side, colour, {1.0f, 1.0f}}}};
        add(q);
    }
}

}  // namespace rac3::spitting_hydra
