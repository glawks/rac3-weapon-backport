// SPDX-License-Identifier: GPL-3.0-or-later
// The Spitting Hydra's own gun: its movements, as hydra_update has them (NTSC-U func_L01_0031FB90), and its glow
// (func_L01_004DF888, item 71). No engine calls here.
#pragma once

#include <cmath>
#include <cstdint>
#include <string>

namespace rac3::spitting_hydra {

enum class Noise { Take, Shot, Charge, Empty, Fizzle, Count };

struct Gun {
    std::string model;     // a .glb in the mod's folder, "" for none: what does not glow on it
    std::string glow;      // what does, another with the same movements
    std::string whole;     // both in one, with a steady glow: for the menus
    float scale = 1.0f;
    float unfold = 0.0f;   // seconds of its first movement, as he draws it
    float rest = 0.0f;     // of its second, over and over
    float charge = 0.0f;   // of its third, over and over while the button is held
};

// What a shot does to the controller (the pattern at D_L01_002AE990): both motors at a steady strength of 255, for
// as long as a count of 7 takes. PAL's is not known: the same time is taken.
constexpr int kRumble = 240;
constexpr int rumble_ticks(bool pal) { return pal ? 7 : 8; }

class GunMotion {
public:
    struct Pose {
        int clip = 1;
        float seconds = 0.0f;
    };

    void put_away() { m_since = -1.0f, m_rest = 0.0f; }

    // One game tick in hand, `drawn` being how long he has had it out.
    Pose tick(const Gun& gun, float seconds, float drawn, bool charging) {
        if (m_since >= 0.0f) {
            m_since += seconds;
            // What has begun is played to its end.
            if (m_since >= gun.charge) m_since = charging && gun.charge > 0.0f ? std::fmod(m_since, gun.charge) : -1.0f;
        } else if (charging && gun.charge > 0.0f) {
            m_since = 0.0f;
        }
        if (m_since >= 0.0f) return {2, m_since};
        if (drawn < gun.unfold) return {0, drawn};
        m_rest = gun.rest > 0.0f ? std::fmod(m_rest + seconds, gun.rest) : 0.0f;
        return {1, m_rest};
    }

private:
    float m_since = -1.0f, m_rest = 0.0f;
};

// Its glow rises and falls the same at every level.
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

}  // namespace rac3::spitting_hydra
