// SPDX-License-Identifier: GPL-3.0-or-later
// The shape of the ray: qwack_beam_reset and qwack_beam_update (src/us/levels/shared/gameplay in rac3-decomp). A line of
// twelve points that lags behind the gun and bends to the enemy, a tube around it, two spirals and rings that run along it.
// Its numbers are for a tick on both kinds of disc, as in RAC3. No engine calls here.
#pragma once

#include <array>
#include <cstddef>

#include "shared/vec.hpp"

namespace rac3::qwack_o_ray {

constexpr std::size_t kRayPoints = 12, kTubeSides = 20, kPulses = 3;
constexpr float kRange = 12.0f;  // units

struct Pulse {
    bool on = false;
    int left = 0;  // ticks
    float opacity = 0.0f, gone = 0.0f, half = 0.0f;
    Vec at, way;
};

class Ray {
public:
    // A tick of shining: from the gun's mouth `from`, the barrel going `barrel`. `reach` is how far it goes, and `target`
    // the place of the enemy it is on, null for none. `strong`: V5.
    void shine(Vec from, Vec barrel, float reach, const Vec* target, bool strong, bool pal);
    // The next one starts straight.
    void stop() { m_on = false; }
    bool on() const { return m_on; }

    const std::array<Vec, kRayPoints>& points() const { return m_points; }
    // Around each point but the first.
    const std::array<std::array<Vec, kTubeSides>, kRayPoints>& rings() const { return m_rings; }
    const std::array<std::array<Vec, kRayPoints>, 2>& spirals() const { return m_spirals; }
    const std::array<Pulse, kPulses>& pulses() const { return m_pulses; }
    float reach() const { return m_step * static_cast<float>(kRayPoints); }

private:
    bool m_on = false;
    float m_step = kRange / kRayPoints;  // between two points
    float m_turn = 0.0f;
    int m_wait = 0;
    std::array<Vec, kRayPoints> m_points{};
    std::array<std::array<Vec, kTubeSides>, kRayPoints> m_rings{};
    std::array<std::array<Vec, kRayPoints>, 2> m_spirals{};
    std::array<Pulse, kPulses> m_pulses{};
};

}  // namespace rac3::qwack_o_ray
