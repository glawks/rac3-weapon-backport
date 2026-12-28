// SPDX-License-Identifier: GPL-3.0-or-later
// The RY3NO's sparks, smoke and blasts, step by step as RAC3's code makes them. The numbers are
// RAC3's, from rac3-decomp and the NTSC-U data. No engine calls here.
#pragma once

#include <cstddef>
#include <vector>

#include "shared/particles.hpp"
#include "shared/random.hpp"
#include "shared/vec.hpp"

namespace rac3::ry3no {

// Levels count from 0 here, as RAC3's do.
class Effects {
public:
    explicit Effects(Particles& particles) : m_particles(particles) {}

    // At the gun as a volley leaves (func_L01_00382890). `carried` is how fast the hero moves, or 0.
    void muzzle(std::size_t level, Vec from, Vec aim, Vec carried);

    // Behind a missile that flew from `before` to `now` in one tick, `step` being its speed for a tick
    // (func_L01_00384F48 at V1, func_L01_003DE1D8 from V3 on; V2 has none).
    void smoke(std::size_t level, Vec before, Vec now, float step);

    // Where a missile ended, seen from `eye`.
    void blast(std::size_t level, Vec at, Vec eye);

    // One game tick.
    void tick(float seconds);
    void clear() { m_later.clear(); }

private:
    struct Later {
        Flare flare;
        float wait;  // seconds
    };
    void first_blast(Vec at, Vec eye);
    void later_blast(Vec at, Vec eye);
    Vec sideways(Vec at, Vec eye, float speed);

    Particles& m_particles;
    Random m_random{3};
    std::vector<Later> m_later;
};

}  // namespace rac3::ry3no
