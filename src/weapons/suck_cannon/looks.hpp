// SPDX-License-Identifier: GPL-3.0-or-later
// How the vortex and the shots look: suck_vortex_tube_draw, suck_arc_draw, suck_take_in_sparkles, suck_shot_trail,
// suck_shot_ricochet, the ends of suck_cannon_shot_update, and agent_comet_update. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/blast.hpp"
#include "shared/comet_art.hpp"
#include "shared/vec.hpp"
#include "weapons/suck_cannon/pace.hpp"
#include "weapons/suck_cannon/pictures.hpp"
#include "weapons/suck_cannon/shots.hpp"
#include "weapons/suck_cannon/vortex.hpp"

namespace rac3::suck_cannon {

// Never more quads than this in one picture of the game. What is left out are the oldest particles.
constexpr std::size_t kMostQuads = 900;

class Looks : public CometArt<Art> {
public:
    explicit Looks(Pace pace, std::uint32_t seed = 21)
        : CometArt(kMostQuads, {Art::Smoke, Art::Glow, Art::Spark}, pace.pal, seed), m_pace(pace) {}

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
    void arcs(const Vortex& vortex);
    void trail(const Shot& s);
    void ended(const ShotEvent& e, Blasts& blasts, Particles& particles);

    Pace m_pace;
    float m_scroll_u = 0.0f, m_scroll_v = 0.0f, m_arc_scroll = 0.0f;
    std::array<float, kRings> m_arc_turns{};
};

}  // namespace rac3::suck_cannon
