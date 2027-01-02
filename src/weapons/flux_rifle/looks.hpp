// SPDX-License-Identifier: GPL-3.0-or-later
// How its shots look: flux_trail_ribbon_draw, flux_trail_tubes_draw, flux_trail_sprites_draw, flux_rifle_shot's flash,
// flux_shot_landing and, through the scope, flux_scope_beam_draw, flux_scope_beam_rings and flux_scope_beam_sparks.
// No engine calls here.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/blast.hpp"
#include "shared/particles.hpp"
#include "shared/quad_art.hpp"
#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "weapons/flux_rifle/pace.hpp"
#include "weapons/flux_rifle/pictures.hpp"
#include "weapons/flux_rifle/rifle.hpp"

namespace rac3::flux_rifle {

// Never more quads than this in one picture of the game. What is left out are the oldest particles.
constexpr std::size_t kMostQuads = 900;

class Looks : public QuadArt<Art> {
public:
    explicit Looks(Pace pace, std::uint32_t seed = 27) : QuadArt(kMostQuads), m_pace(pace), m_random(seed) {}

    void clear();
    // One tick, after the rifle's. `first_person` is whether the game is seen from Ratchet's eyes.
    void tick(const Rifle& rifle, bool first_person, const Eye& eye, Particles& particles, Blasts& blasts);

private:
    // What a shot leaves along its way from V3 on.
    struct Sprite {
        Vec at;
        std::size_t level;
        int left, life;
        float angle, spin;
        float wide, wide_end, high, high_end;
        float age, swing, wobble;
    };
    // A short line of light that flies off from the muzzle.
    struct Ray {
        Vec head, way;  // and how fast, units a tick
        std::size_t level;
        int left, life;
    };
    float any_angle() { return m_random.between(-kPi, kPi); }
    Vec any_way();
    void swell(Vec at, Art art, std::uint32_t colour, int ticks, float from, float to, float spin);
    void sparkles(Vec at, int ticks, int burst_ticks, std::uint32_t first, std::uint32_t second);
    void ribbon_of(const Shot& s, bool first_person);
    void tube_of(const Shot& s);
    void lay(const Shot& s);
    void sprites(bool first_person);
    void flash(const Flash& f);
    void rays();
    void land(const Landing& l, Particles& particles, Blasts& blasts);
    void beam(const Beam& b);
    void beam_line(const Beam& b, float half, std::uint32_t glow);

    Pace m_pace;
    Random m_random;
    std::vector<Sprite> m_sprites;
    std::vector<Ray> m_rays;
    float m_ribbon_scroll = 0.0f;
    float m_beam_scroll[2] = {}, m_ring_scroll[3] = {};
};

}  // namespace rac3::flux_rifle
