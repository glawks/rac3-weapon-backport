// SPDX-License-Identifier: GPL-3.0-or-later
// What is around a disc: the glows on it (func_L01_00372240), the ribbon behind it (func_L01_00372128 and
// fx_trail, func_L01_00408C98), its smoke and sparks (func_L01_00372430, NTSC-U func_L01_00371430), and what a
// bounce throws off (func_L01_00371CA8, NTSC-U func_L01_00370CD8). It makes quads and particles.
// No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/blast.hpp"
#include "shared/particles.hpp"
#include "shared/quads.hpp"
#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "weapons/disc_blade/discs.hpp"
#include "weapons/disc_blade/pictures.hpp"

namespace rac3::disc_blade {

// Where it is all seen from.
struct Eye {
    Vec at, forward, up;
};

class Looks {
public:
    explicit Looks(Particles& particles, std::uint32_t seed = 3) : m_particles(particles), m_random(seed), m_blasts(particles) {}

    // A new tick's picture. The rest goes between this and quads().
    void begin(const Eye& eye);
    void draw(const std::vector<Disc>& discs);
    // One bounced, or went through an enemy.
    void glance(const Disc& disc);
    // One is over. The normal is that of the surface it stands on, at `ground`, and none in the open.
    void burst(const Disc& disc, Vec ground, Vec normal);
    // The blasts' next tick, after all that this one adds.
    void tick_blasts() { m_blasts.tick(m_eye.at); }

    const Quads& quads() const { return m_quads; }
    // The flashes of this tick's bounces, a kind of particle Particles does not have.
    const std::vector<Glint>& glints() const { return m_glints; }
    void clear();

private:
    static constexpr std::size_t kPlaces = 6;

    // The ribbon of one disc.
    struct Ribbon {
        std::uint32_t id = 0;
        bool here = true;
        Vec across;                        // where its edges are, half a unit to each side
        std::array<Vec, kPlaces> places;   // the newest first
        std::size_t count = 0;
    };

    void glows(const Disc& d);
    void smoke(const Disc& d);
    void ribbon(const Disc& d);
    void sprite(Vec at, Art art, std::uint32_t colour, float size, float angle);
    void add(const Quad& q);

    Particles& m_particles;
    Random m_random;
    Blasts m_blasts;
    Eye m_eye;
    Quads m_quads;
    std::vector<Glint> m_glints;
    std::vector<Ribbon> m_ribbons;
    std::uint32_t m_ticks = 0;
};

// How far a disc's glows have turned after `ticks`, on top of where they started.
float glow_turn(int ticks);

}  // namespace rac3::disc_blade
