// SPDX-License-Identifier: GPL-3.0-or-later
// How the games have a value go to another. No engine calls here.
#pragma once

#include <algorithm>
#include <cmath>

namespace rac3 {

// By at most `by`.
inline void approach(float& value, float goal, float by) {
    value = value < goal ? std::min(value + by, goal) : std::max(value - by, goal);
}

// The common part of those below: the speed for what is left to go. True when it gets there in this tick.
inline bool eased_speed(float& speed, float left, float gain, float brake, float most) {
    if (speed * left < 0.0f) {
        speed += speed < 0.0f ? brake : -brake;
        return false;
    }
    const float stop = speed * speed / brake * 0.5f, away = std::fabs(left);
    if (away < stop) {
        approach(speed, 0.0f, stop < away + std::fabs(speed) ? brake : brake * 1.1f);
    } else {
        const float fast = std::min(most, std::sqrt(2.0f * brake * away));
        approach(speed, left < 0.0f ? -fast : fast, gain);
    }
    return std::fabs(speed) >= away;
}
// The games' approach_eased: `value` goes to `goal` with a speed that grows by `gain` a tick, is at most `most`, and falls
// by `brake` in time to stop there.
inline void ease(float& value, float& speed, float goal, float gain, float brake, float most) {
    const float left = goal - value;
    if (speed == 0.0f && left == 0.0f) return;
    if (eased_speed(speed, left, gain, brake, most)) {
        value = goal;
    } else {
        value += speed;
    }
}

// angle_approach: the same the shorter way round, in radians.
inline void turn_to(float& angle, float& speed, float goal, float gain, float brake, float most) {
    const float left = std::remainder(goal - angle, 2.0f * 3.1415927f);
    if (speed == 0.0f && left == 0.0f) return;
    angle = eased_speed(speed, left, gain, brake, most) ? goal : angle + speed;
    angle = std::remainder(angle, 2.0f * 3.1415927f);
}

}  // namespace rac3
