// SPDX-License-Identifier: GPL-3.0-or-later
// The controller's motors, as RAC3 drives them (func_L01_003F22D8 and func_L01_003F26E0). No engine
// calls here.
#pragma once

#include <algorithm>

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
    void stop() { m_left = 0; }

    // One game tick. RAC3 turns the small motor on in as many ticks of 255 as its strength says.
    Motors tick() {
        if (m_left == 0) return {};
        --m_left;
        m_owed += m_strength;
        const bool on = m_owed >= 256;
        if (on) m_owed -= 255;
        return {on, m_strength};
    }

private:
    int m_strength = 0, m_left = 0, m_owed = 0;
};

}  // namespace rac3
