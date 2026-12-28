// SPDX-License-Identifier: GPL-3.0-or-later
// The Nitro Launcher's particles, step by step as RAC3's code makes them: nitro_blast_update, nitro_blast_smoke,
// eruptor_blast_update and enemy_bullet_update (NTSC-U func_L01_0035E718, func_L01_0035FEC8 and
// func_L01_0038A7B8). No engine calls here.
#pragma once

#include <vector>

#include "shared/blast.hpp"
#include "shared/particles.hpp"
#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "weapons/nitro_launcher/charges.hpp"

namespace rac3::nitro_launcher {

class Effects {
public:
    explicit Effects(Particles& particles) : m_particles(particles), m_blasts(particles) {}

    // Each step of a blast's flash: dust along the ground, and the whole screen lit.
    void flashed(const Blast& blast);
    void burst(const Blast& blast, Vec eye);
    void burned(const Blast& blast);
    void flew(const Fragment& fragment);
    void burst(const Fragment& fragment, Vec eye);

    // One game tick, after all of the above.
    void tick(Vec eye);
    void clear();
    float flash() const { return m_lit ? 0.5f : m_blasts.flash(); }

private:
    void glint(Vec at, int ticks, float size, std::uint32_t colour, int opacity, int spin);
    Flare flare(Vec at, int ticks, float size, float end, int opacity, int spin) const;

    Particles& m_particles;
    Blasts m_blasts;
    Random m_random{31};
    bool m_lit_next = false, m_lit = false;
    struct Later {
        Flare flare;
        bool due = false;
    };
    std::vector<Later> m_later;  // for the next tick
};

}  // namespace rac3::nitro_launcher
