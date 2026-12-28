// SPDX-License-Identifier: GPL-3.0-or-later
// The RY3NO's own gun: its movements and the light at its muzzle, as ryno_update has them
// (func_L01_00381720 on PAL, func_L01_003805B0 on NTSC-U), and its glow, as func_L01_004E3650 has it
// (func_L01_004DF888). No engine calls here.
#pragma once

#include <cmath>
#include <cstdint>
#include <string>

namespace rac3::ry3no {

struct Gun {
    std::string model;     // a .glb in the mod's folder, "" for none
    float scale = 1.0f;
    float unfold = 0.0f;   // seconds of its first movement, as he draws it
    float recoil = 0.0f;   // seconds of its third, at each volley. The second is its rest
    std::string glow;      // what glows on `model`, a .glb with the same movements
    std::string whole;     // both in one, with a steady glow
};

// What each volley does to the controller: both of the pattern's steps are 210 of 255 for 10 ticks on
// NTSC-U (D_L01_002B3B90 there). PAL's is not known: 8 is as long, and how RAC3 turns its others.
constexpr int kRumble = 210;
constexpr int rumble_ticks(bool pal) { return pal ? 8 : 10; }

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
        if (m_since >= 0.0f && !m_new) m_since += seconds;
        m_new = false;
        m_brightness = 0.0f;
        if (m_since >= 0.0f && m_since < gun.recoil) return {2, m_since};
        m_since = -1.0f;
        // RAC3 lights the muzzle once the recoil is over, for a quarter of a second.
        if (m_light > 0) {
            const int gone = m_rise + m_fall - m_light;
            m_brightness = gone < m_rise ? static_cast<float>(gone) / static_cast<float>(m_rise)
                                         : static_cast<float>(m_light) / static_cast<float>(m_fall);
            m_lit = true;
            --m_light;
        } else {
            m_lit = false;
        }
        return drawn < gun.unfold ? Pose{0, drawn} : Pose{};
    }

    // Still in its third movement.
    bool recoiling() const { return m_since >= 0.0f; }

    // The light's red. Its green is 0.8 of that and its blue half.
    bool lit() const { return m_lit && m_since < 0.0f; }
    float brightness() const { return m_brightness; }

private:
    int m_rise, m_fall;  // ticks
    int m_light = 0;     // ticks left
    float m_since = -1.0f;
    float m_brightness = 0.0f;
    bool m_new = false, m_lit = false;
};

// The gun's glow rises and falls every 2.57 seconds, the same at every level: RAC3's item 151 there.
// Its phase goes on from where it was when he takes the gun out again.
class GunGlow {
public:
    static constexpr float kRest = 120.0f;               // 0x787878: both classes' own (+0x40)
    static constexpr float kLow = 47.0f, kHigh = 175.0f;  // 0x2F2F2F and 0xAFAFAF

    explicit GunGlow(bool pal) : m_step(pal ? 0.0488692224f : 0.040724352f), m_wait(pal ? 19 : 23) {}

    // One game tick in hand, `drawn` ticks after he drew it. The glow's red, green and blue: 128
    // shows its picture as it is.
    float tick(std::int32_t drawn) {
        if (drawn < m_wait) return kRest;
        m_phase += m_step;
        if (m_phase > kPi) m_phase -= 2.0f * kPi;
        return kLow + (kHigh - kLow) * (std::sin(m_phase) * 0.5f + 0.5f);
    }

private:
    static constexpr float kPi = 3.14159265f;
    float m_step;         // a tick
    std::int32_t m_wait;  // ticks
    float m_phase = 0.0f;
};

}  // namespace rac3::ry3no
