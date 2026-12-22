// SPDX-License-Identifier: GPL-3.0-or-later
// Draws missiles, each as a prop of one of the mod's meshes that points along +X.
#pragma once

#include <vector>

#include "openrac/mod.hpp"

#include "shared/missiles.hpp"
#include "shared/props.hpp"

namespace rac3 {

class MissileProps {
public:
    explicit MissileProps(const char* mesh) : m_props(mesh) {}

    // Every missile where it is now. Those with no prop to be had fly on unseen.
    void draw(const openrac::Mod& mod, std::vector<Missile>& missiles) {
        for (Missile& m : missiles) {
            if (m.waiting()) continue;
            if (m.prop < 0) m.prop = m_props.take(mod);
            if (m.prop < 0) continue;
            const float matrix[16] = {
                m.forward.x,  m.forward.y,  m.forward.z,  0.0f,  //
                m.side.x,     m.side.y,     m.side.z,     0.0f,  //
                m.up.x,       m.up.y,       m.up.z,       0.0f,  //
                m.position.x, m.position.y, m.position.z, 1.0f,
            };
            if (mod.prop_pose(m.prop, matrix)) {
                mod.prop_hide(m.prop, false);
            } else {
                m.prop = -1;  // the port took it out
            }
        }
    }

    // The missile is over: its prop waits for the next one.
    void release(const openrac::Mod& mod, const Missile& m) { m_props.give_back(mod, m.prop); }

    void restart(const openrac::Mod& mod) { m_props.restart(mod); }

private:
    Props m_props;
};

}  // namespace rac3
