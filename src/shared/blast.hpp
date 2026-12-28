// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3's explosion: explosion_spawn, explosion_burst_spawn and explosion_update (PAL func_L01_00330390,
// func_L01_00331230 and func_L01_00330820 in rac3-decomp), with the times NTSC-U has. Its camera shake and
// its ring of bent light are left out: a mod has no faithful way to make them. It hurts nobody: that is the
// weapon's part. No engine calls here.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/particles.hpp"
#include "shared/random.hpp"
#include "shared/vec.hpp"

namespace rac3 {

// As explosion_spawn's arguments, in their order. Colours are 0xBBGGRR, with the opacity on top where there is one.
struct Blast {
    struct Colours {
        std::uint32_t flame = 0x388EF7, flame2 = 0x63F7;
        std::uint32_t spark = 0x407FFF, spark_glow = 0x20FF, spark2 = 0x8FFF, spark3 = 0x3064FF;
        std::uint32_t smoke = 0x7F60A0FF, dome = 0x280000FF, burst = 0x3064FF;
    };
    Vec at;
    int sparks = 0, sparks2 = 0, sparks3 = 0;  // of `spark` with `spark_glow`, of `spark2` and of `spark3`
    int smoke = 0, glares = 0, debris = 0;
    float scale = 1.0f;
    bool dome = false;
    bool flash = false;         // the whole screen, for two ticks
    bool ground_burst = false;  // a ring of flame along what it stands on
    bool spark_ring = false;    // another, any way round
    Colours colours;
    // What it stands on, for the ground burst: a point of it and the way out of it. Without a normal the
    // ring stands any way round, as RAC3's does with nothing near.
    Vec surface, normal;
};

class Blasts {
public:
    explicit Blasts(Particles& particles, std::uint32_t seed = 11) : m_particles(particles), m_random(seed) {}

    // Seen from `eye`.
    void add(const Blast& blast, Vec eye);
    // One game tick.
    void tick(Vec eye);
    void clear() { m_all.clear(), m_flash = 0; }

    // How bright the screen is lit, 0 to 1.
    float flash() const { return m_flash > 0 ? 0.5f : 0.0f; }

private:
    struct Running {
        Blast blast;
        int age = 0;  // ticks
    };
    void sparks(const Blast& b, Vec eye, int count, float size_min, float size_max, float size_end, std::uint32_t colour, int kind,
                bool glow);
    void ring(const Blast& b, Vec at, Vec normal, Vec eye);
    // Level, up to `spread` off the way to the eye on either side.
    Vec sideways(Vec at, Vec eye, float speed, float spread);
    Vec scatter(float by);
    Vec any_way(float speed);

    Particles& m_particles;
    Random m_random;
    std::vector<Running> m_all;
    int m_flash = 0;  // ticks left
};

}  // namespace rac3
