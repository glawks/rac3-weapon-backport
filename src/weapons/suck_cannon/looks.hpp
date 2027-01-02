// SPDX-License-Identifier: GPL-3.0-or-later
// How the vortex and the shots look: suck_vortex_tube_draw, suck_arc_draw, suck_take_in_sparkles, suck_shot_trail,
// suck_shot_ricochet, the ends of suck_cannon_shot_update, and agent_comet_update. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/blast.hpp"
#include "shared/quad_art.hpp"
#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "weapons/suck_cannon/pace.hpp"
#include "weapons/suck_cannon/pictures.hpp"
#include "weapons/suck_cannon/shots.hpp"
#include "weapons/suck_cannon/vortex.hpp"

namespace rac3::suck_cannon {

// Never more quads than this in one picture of the game. What is left out are the oldest particles.
constexpr std::size_t kMostQuads = 900;

class Looks : public QuadArt<Art> {
public:
    explicit Looks(Pace pace, std::uint32_t seed = 21) : QuadArt(kMostQuads), m_pace(pace), m_random(seed) {}

    void clear();
    // At the start of a tick, before the others.
    void start(const Eye& eye);
    void vortex(const Vortex& vortex, std::size_t level);
    // Something goes in or out at the gun's mouth.
    void mouth(Vec muzzle);
    // The shots in flight, and what became of some of them. Crates leave their wreckage to `particles`.
    void shots(const Shots& shots, Blasts& blasts, Particles& particles);
    // At its end: what there is to draw.
    void finish();

private:
    struct Sprite {
        Art art;
        std::uint32_t colour;
        int life;  // ticks of this disc
        float opacity, opacity_end;
        float size, size_end;
        float spin = 1.0f;
        float gravity = 0.0f;
        bool covers = false;
    };
    // comet_end_fx's glow, for a moment where a comet ended.
    struct Afterglow {
        Vec at;
        int left;
    };

    float any_angle() { return m_random.between(-kPi, kPi); }
    Vec jitter(float by);
    void sprite_mote(Vec at, Vec velocity, const Sprite& s);
    void arcs(const Vortex& vortex);
    void trail(const Shot& s);
    void comet(const Shot& s);
    void ended(const ShotEvent& e, Blasts& blasts, Particles& particles);

    Pace m_pace;
    Random m_random;
    float m_scroll_u = 0.0f, m_scroll_v = 0.0f, m_arc_scroll = 0.0f;
    std::array<float, kRings> m_arc_turns{};
    std::vector<Afterglow> m_afterglows;
};

}  // namespace rac3::suck_cannon
