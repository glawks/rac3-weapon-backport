// SPDX-License-Identifier: GPL-3.0-or-later
// The Flux Rifle's own gun: its movements, and what a shot does to the controller. No engine calls here.
#pragma once

#include <cmath>
#include <cstdint>
#include <string>

namespace rac3::flux_rifle {

enum class Noise { Shot, Empty, ZoomIn, ZoomOut, Count };

struct Gun {
    std::string model;    // a .glb in the mod's folder, "" for none. hero_hand_item_glow leaves its glow steady
    float scale = 1.0f;
    float unfold = 0.0f;  // seconds of its first movement, as he draws it
    float rest = 0.0f;    // of its second, over and over
    float kick = 0.0f;    // of its third, at a shot
};

// flux_shot_rumble_pattern: both motors at their strongest. NTSC-U's time is not known: as long is taken.
constexpr int kRumble = 255;
constexpr int rumble_ticks(bool pal) { return pal ? 7 : 8; }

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

}  // namespace rac3::flux_rifle
