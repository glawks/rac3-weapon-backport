// SPDX-License-Identifier: GPL-3.0-or-later
// What the RY3NO leaves of the enemies it kills: V2 to V4 burn them away, V5 turns them to dust.
// RAC3's numbers, from func_L01_00314620 (flames), func_L01_00315350, func_L01_00475770 and
// func_L01_00475910 (dust). No engine calls here.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

#include "shared/enemy_fades.hpp"
#include "shared/particles.hpp"
#include "shared/random.hpp"
#include "shared/vec.hpp"

namespace rac3::ry3no {

enum Death { kBurn, kDust };

// The colours they fade to.
constexpr std::uint32_t kBurnTint = 0x1515FF, kDustTint = 0x8F1010;

class Deaths {
public:
    // The height of the ground under a place, or something far below it.
    using Ground = std::function<float(Vec)>;

    explicit Deaths(Particles& particles) : m_particles(particles) {}

    // One game tick, with the enemies that fade.
    void tick(float seconds, const std::vector<Fading>& fading, Vec eye, const Ground& ground);
    void clear();

    // The game has room for 2048 particles, and its own go missing once they are used up. RAC3 has no
    // such limits: past these, each enemy gets fewer. Dust takes half of what room is left at most, as
    // it lies for seconds, and the next enemy needs some.
    static constexpr std::size_t kMostAsh = 1200, kMostFlames = 600;
    std::size_t ash() const { return m_ash.size(); }

private:
    // One flake. The game has no particle that hangs, falls, lies and fades, so it is one after another.
    struct Ash {
        Vec at;
        float size = 0.0f, gravity = 0.0f, floor = 0.0f, wait = 0.0f;  // wait: seconds to its next part
        int angle = 0, hang = 0, lie = 0, part = 0;
        bool puff = false;
        Picture picture;
    };
    struct Burst {
        std::size_t count;
        float wait;
    };

    void burn(Vec at, float size);
    void smoulder(Vec at);
    void flame(Vec at, float size, int shortest, int longest, float falls);
    void crumble(Vec at, float size, float floor);
    bool next(Ash& ash);  // false once it is gone
    void puff(Vec at);
    Vec any(const Limb& limb);
    Vec any(const Fading& fading);

    Particles& m_particles;
    Random m_random{5};
    std::vector<Ash> m_ash;
    std::vector<Burst> m_flames;
};

}  // namespace rac3::ry3no
