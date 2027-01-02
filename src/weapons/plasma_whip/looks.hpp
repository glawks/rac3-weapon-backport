// SPDX-License-Identifier: GPL-3.0-or-later
// How the whip looks: whip_rope_draw, whip_strand_draw, the particles of whip_rope_hit and whip_link_hit_sparks, the
// scorch marks, whip_wave_dark_puffs, whip_wave_rocks, and the cutting waves (quantum_whip_wave_update and
// cutting_wave_draw). No engine calls here.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/blast.hpp"
#include "shared/quad_art.hpp"
#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "weapons/plasma_whip/pace.hpp"
#include "weapons/plasma_whip/pictures.hpp"
#include "weapons/plasma_whip/whip.hpp"

namespace rac3::plasma_whip {

// Never more quads than this in one picture of the game. What is left out are the oldest particles.
constexpr std::size_t kMostQuads = 900;

class Looks : public QuadArt<Art> {
public:
    explicit Looks(Pace pace, std::uint32_t seed = 9) : QuadArt(kMostQuads), m_pace(pace), m_random(seed) {}

    void clear();
    // At the start of a tick, before the others.
    void start(const Eye& eye);
    // `seen`: the whip is out, and not hidden.
    void whip(const Whip& whip, std::size_t level, bool seen);
    // Where waves break out of the ground.
    void eruptions(const std::vector<Eruption>& all, Blasts& blasts);
    void cuts(const std::vector<CuttingWave>& all);
    // At its end: what there is to draw.
    void finish();

private:
    // particle_spawn_sprite: ticks of 60 a second, and units.
    struct Sprite {
        Art art;
        std::uint32_t colour;
        int life;
        float opacity, opacity_end;
        float size, size_end;
        float spin = 1.0f;
        float gravity = 0.0f;
        bool covers = false;
    };
    // A burn on what the whip touched, with two flames.
    struct Scorch {
        struct Flame {
            Vec at;
            float scroll = 0.0f, speed = 0.0f;
            float wide = 0.0f, high = 0.0f;
            bool flipped = false;
        };
        Vec normal;
        Flame flames[2];
        float strength = 0.0f, change = 0.0f;
        int phase = 0;  // it comes, stays, and goes
        int left = 0;
        bool strong = false;  // V3's colour and above
    };
    struct Ring {
        Vec at;
        float half = 0.0f, angle = 0.0f;
        std::uint32_t colour = 0;
        int age = 0;
    };

    float any_angle() { return m_random.between(-kPi, kPi); }
    bool one_in(int n) { return m_random.whole(0, n - 1) == 0; }
    // rand_direction: any way, `least` to `most` long.
    Vec any_way(float least, float most);
    void sprite_mote(Vec at, Vec velocity, const Sprite& s);
    void rope(const Rope& rope, std::size_t level);
    void strand(const std::vector<Vec>& points, std::uint32_t core, std::uint32_t glow, float half, float wider);
    void rope_particles(const Rope& rope, std::size_t level);
    void touch(const Touch& t, std::size_t level, int embers);
    void flat(Vec at, Vec normal, float half, float angle, Art art, std::uint32_t colour);
    void scorches();

    Pace m_pace;
    Random m_random;
    float m_scroll = 0.0f;
    std::vector<Scorch> m_scorches;
    std::vector<Ring> m_rings;
};

}  // namespace rac3::plasma_whip
