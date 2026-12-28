// SPDX-License-Identifier: GPL-3.0-or-later
// The Annihilator's sparks, smoke and blasts, step by step as RAC3's code makes them: annihilator_muzzle,
// annihilator_muzzle_smoke, annihilator_missile_trail and annihilator_missile_update (NTSC-U func_L01_0036D168,
// func_L01_0036CEF8, func_L01_00398688 and func_L01_00396A20). No engine calls here.
#pragma once

#include <cstddef>
#include <vector>

#include "shared/blast.hpp"
#include "shared/particles.hpp"
#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"
#include "weapons/annihilator/shots.hpp"

namespace rac3::annihilator {

class Effects {
public:
    explicit Effects(Particles& particles) : m_particles(particles), m_blasts(particles) {}

    // At the gun as a rocket leaves. `carried` is how fast the hero moves, or 0.
    void muzzle(Vec from, Vec aim, Vec carried);
    // Six ticks of smoke at the gun follow, `side` and `back` being its own axes.
    void muzzle_smoke(Vec gun, Vec side, Vec back);

    void flew(const Rocket& rocket);
    void burst(const Rocket& rocket, const Contact& contact, Vec eye);
    void burst(const Mine& mine, Vec eye);
    // `near`: within 30 of the hero. There is no smoke further off.
    void flew(const Seeker& seeker, float travelled, bool near);
    void burst(const Seeker& seeker, Vec eye);

    // One game tick, after all of the above.
    void tick(Vec eye);
    void clear();
    float flash() const { return m_blasts.flash(); }

private:
    Vec scatter(float by);

    Particles& m_particles;
    Blasts m_blasts;
    Random m_random{13};
    int m_smoke = 0;  // ticks left at the gun
    struct Later {
        Flare flare;
        bool due = false;
    };
    std::vector<Later> m_later;  // for the next tick
};

}  // namespace rac3::annihilator
