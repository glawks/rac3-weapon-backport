// SPDX-License-Identifier: GPL-3.0-or-later
// The N60 Storm's own gun: its movements and its glow (hero_hand_item_glow, item 47), and what a shot does to the
// controller. No engine calls here.
#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace rac3::n60_storm {

enum class Noise { Shot, Empty, Count };

struct Gun {
    std::string model;     // a .glb in the mod's folder, "" for none: what does not glow on it
    std::string glow;      // what does, another with the same movements. "" when nothing does
    std::string whole;     // both in one, with a steady glow: for the menus
    float scale = 1.0f;
    float unfold = 0.0f;   // seconds of its first movement, as he draws it
    float rest = 0.0f;     // of its second, over and over
    float kick = 0.0f;     // of its third, which only the N90's code starts: at a shot
};

// n60_fire_rumble and the N90's, the Rift Inducer's too: a wave of the controller's small motor between 180 and 120 of
// 255, eight ticks long. PAL's is not known: it is taken to be as long.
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
    static constexpr float kKickSpeed = 3.0f;

    void put_away() { m_rest = 0.0f, m_kick = -1.0f; }
    void fired() { m_kick = 0.0f, m_new = true; }

    // One game tick in hand, `drawn` being how long he has had it out.
    Pose tick(const Gun& gun, float seconds, float drawn) {
        if (m_kick >= 0.0f && !m_new) m_kick += seconds * kKickSpeed;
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

// Its glow goes between red and a pale yellow and back, faster for V1 to V4.
class GunGlow {
public:
    using Colour = std::array<float, 3>;            // red, green and blue: 128 shows its picture as it is
    static constexpr float kRest = 140.0f, kLastRest = 150.0f;  // 0x8C8C8C and 0x969696: the classes' own (+0x40)

    explicit GunGlow(bool pal) : m_pal(pal) {}

    // One game tick in hand, `drawn` ticks after he drew it.
    Colour tick(std::int32_t drawn, bool last) {
        const float rest = last ? kLastRest : kRest;
        if (drawn < (m_pal ? 19 : 23)) return {rest, rest, rest};
        m_phase = std::remainder(m_phase + (last ? 130.0f : 190.0f) * 0.017453292f / (m_pal ? 50.0f : 60.0f), 2.0f * 3.14159265f);
        const float t = std::sin(m_phase) * 0.5f + 0.5f;
        // 0x0028C8 and 0x10B4B4, blue first.
        return {200.0f + (180.0f - 200.0f) * t, 40.0f + (180.0f - 40.0f) * t, 16.0f * t};
    }

private:
    bool m_pal;
    float m_phase = 0.0f;
};

}  // namespace rac3::n60_storm
