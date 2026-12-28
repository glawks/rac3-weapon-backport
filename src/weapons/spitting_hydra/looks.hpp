// SPDX-License-Identifier: GPL-3.0-or-later
// How the Spitting Hydra's charge, marks and arcs look: hydra_charge_draw, hydra_fire_draw, hydra_arc_strip_draw,
// hydra_marks_draw, hydra_muzzle_glows and hydra_glare_spawn. No engine calls here.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/particles.hpp"
#include "shared/quads.hpp"
#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "weapons/spitting_hydra/pictures.hpp"
#include "weapons/spitting_hydra/storm.hpp"

namespace rac3::spitting_hydra {

struct Eye {
    Vec at, forward, up;  // the last two are unit vectors
};

class Looks {
public:
    explicit Looks(Particles& particles, std::uint32_t seed = 3) : m_particles(particles), m_random(seed) {}

    void clear();
    // One tick, after the storm's. `in_hand` is whether the gun is.
    void tick(const Storm& storm, bool in_hand, const Eye& eye);
    const Quads& quads() const { return m_quads; }

private:
    struct Ray {
        Vec at, velocity;
        int ticks;
    };

    template <std::size_t N>
    void strip(const std::array<Vec, N>& points, std::size_t pieces, int strength, float half, float wider);
    void sprite(Vec at, Art art, std::uint32_t colour, float half, float nearer, float angle, Quad::Blend blend, bool hides);
    void mark(Vec at, bool full);
    void muzzle(Vec at, float charge);
    void rays();
    void add(const Quad& q);

    Particles& m_particles;
    Random m_random;
    Eye m_eye;
    Quads m_quads;
    std::vector<Ray> m_rays;
    float m_turn = 0.0f;
};

}  // namespace rac3::spitting_hydra
