// SPDX-License-Identifier: GPL-3.0-or-later
// What leaves the whip: the shock wave of a slam from V4 on, which runs along the ground (whip_shock_wave_update), and
// the cutting waves of V5's swings (quantum_whip_wave_update). NTSC-U func_L01_00393690 and func_L01_003D6740 in
// rac3-decomp. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <functional>
#include <vector>

#include "shared/vec.hpp"
#include "weapons/plasma_whip/pace.hpp"

namespace rac3::plasma_whip {

// Where a shock wave breaks out of the ground.
struct Eruption {
    Vec at;
    bool last = false;  // V5's
};
constexpr float kEruptionReach = 2.0f, kEruptionPart = 0.5f;

class ShockWaves {
public:
    // The ground between two points.
    using Ground = std::function<bool(Vec from, Vec to, Vec& at)>;

    explicit ShockWaves(Pace pace) : m_pace(pace) {}

    void start(Vec at, Vec forward, bool last) { m_waves.push_back({at, unit(forward) * m_pace.a_tick(45.0f), 0, last}); }
    // One game tick: where they break out in it.
    std::vector<Eruption> tick(const Ground& ground);
    void clear() { m_waves.clear(); }
    bool any() const { return !m_waves.empty(); }

private:
    struct Wave {
        Vec at, step;
        int age = 0;
        bool last = false;
    };
    Pace m_pace;
    int m_ticks = 0;
    std::vector<Wave> m_waves;
};

struct CuttingWave {
    static constexpr std::size_t kPoints = 7;
    Vec at, step;      // units a tick
    Vec along, back;   // its own x and y: the way it is wide, and the way its ends trail
    int left = 0;      // ticks
    int age = 0;
    std::vector<Vec> trail;  // where it was every eighth tick, the newest first

    // Its crescent, from one end to the other.
    std::array<Vec, kPoints> points() const;
};
constexpr float kWaveHalf = 2.25f;  // of its trail

class CuttingWaves {
public:
    explicit CuttingWaves(Pace pace) : m_pace(pace) {}

    void start(Vec at, Vec way);
    void tick();
    const std::vector<CuttingWave>& all() const { return m_waves; }
    void clear() { m_waves.clear(); }

private:
    Pace m_pace;
    std::vector<CuttingWave> m_waves;
};

}  // namespace rac3::plasma_whip
