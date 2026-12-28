// SPDX-License-Identifier: GPL-3.0-or-later
// The Rift Inducer's own gun: its movements, and its glow as func_L01_004E3650 has it (NTSC-U
// func_L01_004DF888, item 95 there). No engine calls here.
#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "weapons/rift_inducer/balance.hpp"

namespace rac3::rift_inducer {

struct Gun {
    std::string model;     // a .glb in the mod's folder, "" for none
    std::string glow;      // what glows on it, a .glb with the same movements
    std::string whole;     // both in one, with a steady glow: for the menus
    float scale = 1.0f;
    float unfold = 0.0f;   // seconds of its first movement, as he draws it
    float recoil = 0.0f;   // seconds of its third, at each shot. The second is its rest
};

// Pattern D_L01_002B3AC0 (NTSC-U) of the controller's small motor: a wave between 180 and 120 of 255,
// eight ticks long. PAL's is not known: it is taken to be as long.
inline std::vector<int> rumble(bool pal) {
    const std::vector<int> ntsc = {171, 150, 129, 120, 129, 150, 171, 180, 171};
    return pal ? std::vector<int>(ntsc.begin(), ntsc.end() - 1) : ntsc;
}

class GunMotion {
public:
    struct Pose {
        int clip = 1;
        float seconds = 0.0f;
    };

    void fired() { m_since = 0.0f, m_new = true; }
    void put_away() { m_since = -1.0f, m_new = false; }

    // One game tick in hand, `drawn` being how long he has had it out. Call it after fired().
    Pose tick(const Gun& gun, float seconds, float drawn) {
        if (m_since >= 0.0f && !m_new) m_since += seconds;
        m_new = false;
        if (m_since >= 0.0f && m_since < gun.recoil) return {2, m_since};
        m_since = -1.0f;
        return drawn < gun.unfold ? Pose{0, drawn} : Pose{};
    }

private:
    float m_since = -1.0f;
    bool m_new = false;
};

// Its glow rises and falls, faster and brighter at V5. Its phase goes on from where it was when he takes
// the gun out again.
class GunGlow {
public:
    static constexpr float kRest = 120.0f;  // 0x787878: both classes' own (+0x40)

    explicit GunGlow(bool pal) : m_pal(pal) {}

    // One game tick in hand at `level` (0 for V1), `drawn` ticks after he drew it. Red, green and blue:
    // 128 shows its picture as it is.
    float tick(std::int32_t drawn, std::size_t level) {
        const bool last = level + 1 >= kLevels;
        if (!lit(drawn)) return kRest;
        m_phase += last ? (m_pal ? 0.0558505394f : 0.0465421155f) : (m_pal ? 0.0488692224f : 0.040724352f);
        if (m_phase > kPi) m_phase -= 2.0f * kPi;
        const float low = last ? 79.0f : 47.0f, high = last ? 191.0f : 175.0f;
        return low + (high - low) * (std::sin(m_phase) * 0.5f + 0.5f);
    }
    bool lit(std::int32_t drawn) const { return drawn >= (m_pal ? 19 : 23); }

private:
    static constexpr float kPi = 3.14159265f;
    bool m_pal;
    float m_phase = 0.0f;
};

}  // namespace rac3::rift_inducer
