// SPDX-License-Identifier: GPL-3.0-or-later
// The controller's motors, as RAC3 drives them (func_L01_003F22D8 and func_L01_003F26E0). No engine
// calls here.
#pragma once

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

namespace rac3 {

class Rumble {
public:
    struct Motors {
        bool small = false;  // it only knows on and off
        int large = 0;       // to 255
    };

    // Both motors, `strength` of 255, for `ticks`.
    void start(int strength, int ticks) {
        m_strength = strength;
        m_left = std::max(m_left, ticks);
    }
    // The small motor alone, with the strength of each tick. Not while either is running, as RAC3 has no
    // room for a pattern of eight steps then.
    void start_small(std::vector<int> strengths) {
        if (m_left == 0 && m_at >= m_small.size()) m_small = std::move(strengths), m_at = 0;
    }
    void stop() {
        m_left = 0;
        m_small.clear();
        m_at = 0;
    }

    // One game tick. RAC3 turns the small motor on in as many ticks of 255 as its strength says, and
    // takes the middle of two patterns.
    Motors tick() {
        const bool both = m_left > 0, small = m_at < m_small.size();
        if (!both && !small) return {};
        int strength = both ? m_strength : 0;
        if (both) --m_left;
        if (small) strength = (strength + m_small[m_at++]) / (both ? 2 : 1);
        m_owed += strength;
        const bool on = m_owed >= 256;
        if (on) m_owed -= 255;
        return {on, both ? m_strength : 0};
    }

private:
    int m_strength = 0, m_left = 0, m_owed = 0;
    std::vector<int> m_small;
    std::size_t m_at = 0;
};

}  // namespace rac3
