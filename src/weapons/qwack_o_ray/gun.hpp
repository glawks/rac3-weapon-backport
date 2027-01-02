// SPDX-License-Identifier: GPL-3.0-or-later
// The Qwack-O-Ray's own gun: its movements and its glow (hero_hand_item_glow, item 143). No engine calls here.
#pragma once

#include <cmath>
#include <cstdint>
#include <string>

#include "weapons/qwack_o_ray/pace.hpp"

namespace rac3::qwack_o_ray {

struct Gun {
    std::string model;     // a .glb in the mod's folder, "" for none: what does not glow on it
    std::string glow;      // what does, another with the same movements. "" when nothing does
    std::string whole;     // both in one, with a steady glow: for the menus
    float scale = 1.0f;
    float unfold = 0.0f;   // seconds of its first movement, as he draws it
    float rest = 0.0f;     // of its second, over and over
    float shines = 0.0f;   // of its third, over and over while it shines
};

class GunMotion {
public:
    struct Pose {
        int clip = 1;
        float seconds = 0.0f;
    };

    void put_away() { m_rest = 0.0f, m_shine = -1.0f; }

    // One game tick in hand, `drawn` being how long he has had it out.
    Pose tick(const Gun& gun, float seconds, float drawn, bool shining) {
        if (shining && m_shine < 0.0f) m_shine = 0.0f;
        if (m_shine >= 0.0f) {
            const Pose now = {2, m_shine};
            m_shine += seconds;
            if (m_shine >= gun.shines) m_shine = shining && gun.shines > 0.0f ? std::fmod(m_shine, gun.shines) : -1.0f;
            m_rest = 0.0f;
            return now;
        }
        if (drawn < gun.unfold) return {0, drawn};
        m_rest = gun.rest > 0.0f ? std::fmod(m_rest + seconds, gun.rest) : 0.0f;
        return {1, m_rest};
    }

private:
    float m_rest = 0.0f, m_shine = -1.0f;
};

// Its glow goes between dark and bright and back.
class GunGlow {
public:
    static constexpr float kRest = 120.0f;  // 0x787878: the class's own (+0x40)

    explicit GunGlow(Pace pace) : m_pace(pace) {}

    // One game tick in hand, `drawn` ticks after he drew it. 128 shows its picture as it is.
    float tick(std::int32_t drawn) {
        if (drawn < m_pace.ticks(23)) return kRest;
        m_phase = std::remainder(m_phase + m_pace.a_tick(140.0f * 0.017453292f), 2.0f * 3.14159265f);
        return 47.0f + 128.0f * (std::sin(m_phase) * 0.5f + 0.5f);  // 0x2F2F2F to 0xAFAFAF
    }

private:
    Pace m_pace;
    float m_phase = 0.0f;
};

}  // namespace rac3::qwack_o_ray
