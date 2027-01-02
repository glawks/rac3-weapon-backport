// SPDX-License-Identifier: GPL-3.0-or-later
// The Infector's own gun: its movements and its glow (hero_hand_item_glow, item 55), and what a shot does to the
// controller. No engine calls here.
#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <string>

#include "weapons/infector/pace.hpp"

namespace rac3::infector {

struct Gun {
    std::string model;     // a .glb in the mod's folder, "" for none: what does not glow on it
    std::string glow;      // what does, another with the same movements. "" when nothing does
    std::string whole;     // both in one, with a steady glow: for the menus
    float scale = 1.0f;
    float unfold = 0.0f;   // seconds of its first movement, as he draws it
    float rest = 0.0f;     // of its second, over and over
    float kick = 0.0f;     // of its third, at a shot
};

// V5's shot alone shakes the controller: both motors at 140 of 255 for five ticks, the Annihilator's strength. PAL's pattern
// has the same numbers.
constexpr int kRumble = 140, kRumbleTicks = 5;

class GunMotion {
public:
    struct Pose {
        int clip = 1;
        float seconds = 0.0f;
    };

    void put_away() { m_rest = 0.0f, m_kick = -1.0f; }
    void fired() { m_kick = 0.0f, m_new = true; }

    // One game tick in hand, `drawn` being how long he has had it out.
    Pose tick(const Gun& gun, float seconds, float drawn) {
        if (m_kick >= 0.0f && !m_new) m_kick += seconds;
        m_new = false;
        if (m_kick >= 0.0f && m_kick < gun.kick) return {2, m_kick};
        m_kick = -1.0f;
        if (drawn < gun.unfold) return {0, drawn};
        m_rest = gun.rest > 0.0f ? std::fmod(m_rest + seconds, gun.rest) : 0.0f;
        return {1, m_rest};
    }

private:
    float m_rest = 0.0f, m_kick = -1.0f;
    bool m_new = false;
};

// Its glow goes between a dark and a pale green and back.
class GunGlow {
public:
    using Colour = std::array<float, 3>;       // red, green and blue: 128 shows its picture as it is
    static constexpr float kRest = 140.0f;     // 0x8C8C8C: both classes' own (+0x40)

    explicit GunGlow(Pace pace) : m_pace(pace) {}

    // One game tick in hand, `drawn` ticks after he drew it.
    Colour tick(std::int32_t drawn) {
        if (drawn < m_pace.ticks(23)) return {kRest, kRest, kRest};
        m_phase = std::remainder(m_phase + m_pace.a_tick(160.0f * 0.017453292f), 2.0f * 3.14159265f);
        const float t = std::sin(m_phase) * 0.5f + 0.5f;
        // 0x2F4F2F and 0x8FBF8F.
        return {47.0f + 96.0f * t, 79.0f + 112.0f * t, 47.0f + 96.0f * t};
    }

private:
    Pace m_pace;
    float m_phase = 0.0f;
};

}  // namespace rac3::infector
