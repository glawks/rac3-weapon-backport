// SPDX-License-Identifier: GPL-3.0-or-later
// The Disc Blade Gun's own gun: its movements, as disc_blade_update has them. No engine calls here.
#pragma once

#include <string>

namespace rac3::disc_blade {

struct Gun {
    std::string model;     // a .glb in the mod's folder, "" for none
    float scale = 1.0f;
    float unfold = 0.0f;   // seconds of its first movement, as he draws it
    float recoil = 0.0f;   // seconds of its third, at each shot. The second is its rest
};

class GunMotion {
public:
    struct Pose {
        int clip = 1;
        float seconds = 0.0f;
    };

    void fired() { m_since = 0.0f, m_new = true; }
    void put_away() { m_since = -1.0f, m_new = false; }

    // One game tick in hand, `drawn` being how long he has had it out. Call it after fired().
    Pose tick(const Gun& gun, float seconds, float drawn) {
        if (m_since >= 0.0f && !m_new) m_since += seconds;
        m_new = false;
        if (m_since >= 0.0f && m_since < gun.recoil) return {2, m_since};
        m_since = -1.0f;
        return drawn < gun.unfold ? Pose{0, drawn} : Pose{};
    }

private:
    float m_since = -1.0f;
    bool m_new = false;
};

}  // namespace rac3::disc_blade
