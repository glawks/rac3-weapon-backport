// SPDX-License-Identifier: GPL-3.0-or-later
// The Annihilator's own gun: its movements and the light at its muzzle, as annihilator_update has them
// (NTSC-U func_L01_0036D5A0), and its glow (func_L01_004DF888, item 63). No engine calls here.
#pragma once

#include <cmath>
#include <cstdint>
#include <string>

namespace rac3::annihilator {

struct Gun {
    std::string model;     // a .glb in the mod's folder, "" for none: what does not glow on it
    std::string glow;      // what does, another with the same movements
    std::string whole;     // both in one, with a steady glow: for the menus
    float scale = 1.0f;
    float unfold = 0.0f;   // seconds of its first movement, as he draws it
    float recoil = 0.0f;   // seconds of its third, at each shot. The second is its rest
    float recoil_speed = 1.0f;  // how much faster than that it goes
};

// What each shot does to the controller: the pattern at D_L01_002B39C0 is a steady 140 of 255 for both motors,
// for as long as its count of 5 takes to run out. PAL's is not known: 5 is as long.
constexpr int kRumble = 140;
constexpr int rumble_ticks(bool pal) { return pal ? 5 : 6; }

class GunMotion {
public:
    struct Pose {
        int clip = 1;
        float seconds = 0.0f;
    };

    explicit GunMotion(bool pal) : m_rise(pal ? 2 : 3), m_fall(pal ? 10 : 12) {}

    void fired() {
        m_since = 0.0f;
        m_light = m_rise + m_fall;
        m_new = true;
    }
    void put_away() {
        m_light = 0, m_since = -1.0f;
        m_new = m_lit = false;
    }

    // One game tick in hand, `drawn` being how long he has had it out. Call it after fired().
    Pose tick(const Gun& gun, float seconds, float drawn) {
        if (m_since >= 0.0f && !m_new) m_since += seconds * gun.recoil_speed;
        m_new = false;
        m_lit = false;
        if (m_since >= 0.0f && m_since < gun.recoil) return {2, m_since};
        m_since = -1.0f;
        // RAC3 lights the muzzle once the recoil is over, for a quarter of a second.
        if (m_light > 0) {
            const int gone = m_rise + m_fall - m_light;
            m_brightness = gone < m_rise ? static_cast<float>(gone) / static_cast<float>(m_rise)
                                         : static_cast<float>(m_light) / static_cast<float>(m_fall);
            m_lit = true;
            --m_light;
        }
        return drawn < gun.unfold ? Pose{0, drawn} : Pose{};
    }

    // Still in its third movement: it cannot fire.
    bool recoiling() const { return m_since >= 0.0f; }
    // The light's red. Its green is 0.8 of that and its blue half.
    bool lit() const { return m_lit; }
    float brightness() const { return m_brightness; }

private:
    int m_rise, m_fall;  // ticks
    int m_light = 0;     // ticks left
    float m_since = -1.0f;
    float m_brightness = 0.0f;
    bool m_new = false, m_lit = false;
};

// Its glow rises and falls the same at every level.
class GunGlow {
public:
    static constexpr float kRest = 120.0f;  // 0x787878: the classes' own (+0x40), as the mod's other guns have it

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

}  // namespace rac3::annihilator
