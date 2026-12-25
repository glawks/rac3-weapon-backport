// SPDX-License-Identifier: GPL-3.0-or-later
// The Disc Blade Gun's own gun: its movements, as disc_blade_update has them. No engine calls here.
#pragma once

#include <cmath>
#include <cstdint>
#include <string>

namespace rac3::disc_blade {

struct Gun {
    std::string model;     // a .glb in the mod's folder, "" for none: what does not glow on it
    std::string glow;      // what does, another with the same movements
    std::string whole;     // both in one, with a steady glow: for the menus
    float scale = 1.0f;
    float unfold = 0.0f;   // seconds of its first movement, as he draws it
    float recoil = 0.0f;   // seconds of its third, at each shot. The second is its rest
};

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

// Its glow rises and falls the same at every level, item 79 of func_L01_004E3650 (NTSC-U func_L01_004DF888).
class GunGlow {
public:
    static constexpr float kRest = 120.0f;  // 0x787878: both classes' own (+0x40)

    explicit GunGlow(bool pal) : m_pal(pal) {}

    // One game tick in hand, `drawn` ticks after he drew it. For all three colours: 128 shows its picture as
    // it is.
    float tick(std::int32_t drawn) {
        if (drawn < (m_pal ? 19 : 23)) return kRest;
        m_phase = std::remainder(m_phase + (m_pal ? 0.0488692224f : 0.040724352f), 2.0f * 3.14159265f);
        return 47.0f + 128.0f * (std::sin(m_phase) * 0.5f + 0.5f);
    }

private:
    bool m_pal;
    float m_phase = 0.0f;
};

}  // namespace rac3::disc_blade
