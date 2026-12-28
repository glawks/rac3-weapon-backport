// SPDX-License-Identifier: GPL-3.0-or-later
// The Nitro Launcher's own gun: its movements, as nitro_update has them (NTSC-U func_L01_0036E360), and its glow
// (func_L01_004DF888, item 119). No engine calls here.
#pragma once

#include <cmath>
#include <cstdint>
#include <string>

namespace rac3::nitro_launcher {

struct Gun {
    std::string model;     // a .glb in the mod's folder, "" for none: what does not glow on it
    std::string glow;      // what does, another with the same movements. "" when nothing does
    std::string whole;     // both in one, with a steady glow: for the menus
    float scale = 1.0f;
    float unfold = 0.0f;   // seconds of its first movement, as he draws it
    float kick = 0.0f;     // seconds of its third, at each shot. The second is its rest, over and over
    float rest = 0.0f;
};

// What each shot does to the controller (the patterns at D_L01_002B39C0 and D_L01_002B3CE0), and the Eruptor's
// blast (D_L01_002B3DE0): both motors at a steady strength of 255, for as long as a count of 5, 7 or 10 takes. PAL's
// are not known: the same time is taken.
constexpr int kRumble = 140, kBlastRumble = 210;
constexpr int rumble_ticks(bool pal, bool last) { return last ? (pal ? 7 : 8) : pal ? 5 : 6; }
constexpr int blast_rumble_ticks(bool pal) { return pal ? 9 : 11; }

class GunMotion {
public:
    struct Pose {
        int clip = 1;
        float seconds = 0.0f;
    };

    void fired() { m_since = 0.0f, m_new = true; }
    void put_away() { m_since = -1.0f, m_new = false, m_rest = 0.0f; }

    // One game tick in hand, `drawn` being how long he has had it out. Call it after fired().
    Pose tick(const Gun& gun, float seconds, float drawn) {
        if (m_since >= 0.0f && !m_new) m_since += seconds;
        m_new = false;
        if (m_since >= 0.0f && m_since < gun.kick) return {2, m_since};
        m_since = -1.0f;
        if (drawn < gun.unfold) return {0, drawn};
        m_rest = gun.rest > 0.0f ? std::fmod(m_rest + seconds, gun.rest) : 0.0f;
        return {1, m_rest};
    }

private:
    float m_since = -1.0f, m_rest = 0.0f;
    bool m_new = false;
};

// Its glow rises and falls the same at every level.
class GunGlow {
public:
    static constexpr float kRest = 140.0f;  // 0x8C8C8C: the classes' own (+0x40)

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

}  // namespace rac3::nitro_launcher
