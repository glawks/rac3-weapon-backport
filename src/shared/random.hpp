// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace rac3 {

class Random {
public:
    explicit Random(std::uint32_t seed = 1) : m_state(seed != 0 ? seed : 1) {}

    float between(float from, float to) {
        next();
        return from + (to - from) * (static_cast<float>(m_state >> 8) / 16777216.0f);
    }
    // As between(), and as often below 0 as above.
    float either_way(float from, float to) {
        const float value = between(from, to);
        return coin() ? value : -value;
    }
    int whole(int from, int to) { return from + static_cast<int>(between(0.0f, static_cast<float>(to - from) + 0.999f)); }
    bool coin() { return between(0.0f, 1.0f) < 0.5f; }

private:
    void next() {  // xorshift32
        m_state ^= m_state << 13;
        m_state ^= m_state >> 17;
        m_state ^= m_state << 5;
    }
    std::uint32_t m_state;
};

}  // namespace rac3
