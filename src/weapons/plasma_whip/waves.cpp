// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/plasma_whip/waves.hpp"

#include <algorithm>

namespace rac3::plasma_whip {

std::vector<Eruption> ShockWaves::tick(const Ground& ground) {
    std::vector<Eruption> out;
    ++m_ticks;
    for (Wave& w : m_waves) {
        w.at = w.at + w.step;
        ++w.age;
        if (m_ticks % 3 != 0 || w.age < m_pace.ticks(11)) continue;
        // From six behind it, so that the first ones come up beside him.
        const Vec from = w.at - unit(w.step) * 6.0f;
        Vec at;
        if (ground(from, from - Vec{0.0f, 0.0f, 10.0f}, at)) out.push_back({at, w.last});
    }
    m_waves.erase(std::remove_if(m_waves.begin(), m_waves.end(), [&](const Wave& w) { return w.age >= m_pace.ticks(41); }), m_waves.end());
    return out;
}

std::array<Vec, CuttingWave::kPoints> CuttingWave::points() const {
    // The joints of class 7352 at the 0.1 it is made with, and its y three times as long.
    constexpr float kX[kPoints] = {2.40f, 1.849f, 0.799f, 0.001f, -0.799f, -1.849f, -2.40f};
    constexpr float kY[kPoints] = {2.25f, 1.223f, 0.335f, 0.019f, 0.336f, 1.222f, 2.25f};
    std::array<Vec, kPoints> all;
    for (std::size_t i = 0; i < kPoints; ++i) all[i] = at + along * kX[i] + back * kY[i];
    return all;
}

void CuttingWaves::start(Vec at, Vec way) {
    CuttingWave w;
    const Vec ahead = unit(way);
    w.at = at, w.step = ahead * m_pace.a_tick(30.0f);
    w.along = unit(cross({0.0f, 0.0f, 1.0f}, ahead), {0.0f, 1.0f, 0.0f}), w.back = ahead * -1.0f;
    w.left = m_pace.ticks(40);
    w.trail = {at};
    m_waves.push_back(w);
}

void CuttingWaves::tick() {
    for (CuttingWave& w : m_waves) {
        w.at = w.at + w.step;
        --w.left, ++w.age;
        if (w.age % 8 != 0) continue;
        w.trail.insert(w.trail.begin(), w.at);
        if (w.trail.size() > 8) w.trail.pop_back();
    }
    m_waves.erase(std::remove_if(m_waves.begin(), m_waves.end(), [](const CuttingWave& w) { return w.left <= 0; }), m_waves.end());
}

}  // namespace rac3::plasma_whip
