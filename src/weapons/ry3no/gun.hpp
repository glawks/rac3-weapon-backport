// SPDX-License-Identifier: GPL-3.0-or-later
// The RY3NO's own gun: its movements and the light at its muzzle, as ryno_update has them
// (func_L01_00381720 on PAL, func_L01_003805B0 on NTSC-U). No engine calls here.
#pragma once

#include <string>

namespace rac3::ry3no {

struct Gun {
    std::string model;     // a .glb in the mod's folder, "" for none
    float scale = 1.0f;
    float unfold = 0.0f;   // seconds of its first movement, as he draws it
    float recoil = 0.0f;   // seconds of its third, at each volley. The second is its rest
};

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

}  // namespace rac3::ry3no
