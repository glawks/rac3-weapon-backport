// SPDX-License-Identifier: GPL-3.0-or-later
// The vortex at the gun's mouth: suck_vortex_start, suck_vortex_update, suck_vortex_release and suck_vortex_fade (PAL
// func_L01_003649E8 and after in rac3-decomp). Ten rings, each bending after the one before it, and what rides in on them.
// No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "weapons/suck_cannon/pace.hpp"

namespace rac3::suck_cannon {

constexpr std::size_t kRings = 10, kRingPoints = 20;
constexpr float kRingsApart = 1.0f;

// A puff of smoke, or a piece of rubble, that the vortex draws in.
struct Rider {
    Vec at;
    bool rubble = false, covers = false;
    int picture = 0;              // of rubble: 0 is the small one, 1 to 3 the rocks
    std::uint32_t colour = 0;
    float size = 0.0f;            // units
    float angle = 0.0f, spin = 0.0f;
    float strength = 0.0f;        // 0 to 128
    std::size_t ring = 0;         // on its way from this one to the one before
    std::size_t point = 0;        // and between this place of the rings and the one before it
    float along = 0.0f, around = 0.0f;
    float speed = 0.0f, turns = 0.0f;
    int left = 200;               // ticks: it fades by them
    bool loose = false;           // the sucking is over, and it drifts off
    Vec drift;
};

class Vortex {
public:
    // Whether anything of the level is between two places, and where.
    using Wall = std::function<bool(Vec from, Vec to, Vec& at)>;

    explicit Vortex(Pace pace, std::uint32_t seed = 13) : m_pace(pace), m_random(seed) {}

    // One tick of sucking. `forward` and `up` are unit vectors, across each other. `level` is from 0.
    void suck(Vec muzzle, Vec forward, Vec up, std::size_t level, const Wall& wall);
    // One tick without.
    void release();
    void clear();

    bool open() const { return m_open; }
    // Something of it is still to be seen.
    bool seen() const { return m_open || !m_riders.empty() || m_strength[1] > 0; }
    const std::array<Vec, kRings>& centres() const { return m_centres; }
    const std::array<std::array<Vec, kRingPoints>, kRings>& points() const { return m_points; }
    // Of each ring. 0x20 and more is all of it.
    const std::array<int, kRings>& strength() const { return m_strength; }
    const std::vector<Rider>& riders() const { return m_riders; }

private:
    void rings(Vec muzzle, Vec forward, Vec up);
    void ride(Vec muzzle, std::size_t level);
    // The loose ones, and out with all that are done.
    void drift();

    Pace m_pace;
    Random m_random;
    bool m_open = false;
    std::array<Vec, kRings> m_centres{};
    std::array<std::array<Vec, kRingPoints>, kRings> m_points{};
    std::array<int, kRings> m_strength{};
    std::array<float, kRings> m_rates{};
    Vec m_wander_from, m_wander_to;  // off the way, along the aim's own axes
    float m_wander_angle = 0.0f, m_phase = 0.0f;
    int m_wander = 0;
    std::vector<Rider> m_riders;
};

}  // namespace rac3::suck_cannon
