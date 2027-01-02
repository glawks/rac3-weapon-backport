// SPDX-License-Identifier: GPL-3.0-or-later
// The Shock Blaster's own gun: its movements and its glow (hero_hand_item_glow, item 39), and what a shot does to the
// controller. No engine calls here.
#pragma once

#include <cmath>
#include <cstdint>
#include <string>

namespace rac3::shock_blaster {

// Ready is V1 to V4's pump, and V5's as it can fire again.
enum class Noise { Shot, Beam, Ready, Empty, Charge, Count };

struct Gun {
    std::string model;     // a .glb in the mod's folder, "" for none: what does not glow on it
    std::string glow;      // what does, another with the same movements. "" when nothing does
    std::string whole;     // both in one, with a steady glow: for the menus
    float scale = 1.0f;
    float unfold = 0.0f;   // seconds of its first movement, as he draws it
    float rest = 0.0f;     // of its second, over and over. Neither gun's code starts the third
};

// shock_blaster_rumble_pattern and shock_cannon_rumble_pattern are the same: both motors at a steady 210 of 255, as
// the RY3NO's. PAL's time is not known: as long is taken.
constexpr int kRumble = 210;
constexpr int rumble_ticks(bool pal) { return pal ? 8 : 10; }

class GunMotion {
public:
    struct Pose {
        int clip = 1;
        float seconds = 0.0f;
    };

    void put_away() { m_rest = 0.0f; }

    // One game tick in hand, `drawn` being how long he has had it out.
    Pose tick(const Gun& gun, float seconds, float drawn) {
        if (drawn < gun.unfold) return {0, drawn};
        m_rest = gun.rest > 0.0f ? std::fmod(m_rest + seconds, gun.rest) : 0.0f;
        return {1, m_rest};
    }

private:
    float m_rest = 0.0f;
};

// Its glow rises and falls the same at every level.
class GunGlow {
public:
    static constexpr float kRest = 140.0f;  // 0x8C8C8C: both classes' own (+0x40)

    explicit GunGlow(bool pal) : m_pal(pal) {}

    // One game tick in hand, `drawn` ticks after he drew it. For all three colours: 128 shows its picture as
    // it is.
    float tick(std::int32_t drawn) {
        if (drawn < (m_pal ? 19 : 23)) return kRest;
        m_phase = std::remainder(m_phase + 160.0f * 0.017453292f / (m_pal ? 50.0f : 60.0f), 2.0f * 3.14159265f);
        return 63.0f + 192.0f * (std::sin(m_phase) * 0.5f + 0.5f);
    }

private:
    bool m_pal;
    float m_phase = 0.0f;
};

}  // namespace rac3::shock_blaster
