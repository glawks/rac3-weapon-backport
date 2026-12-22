// SPDX-License-Identifier: GPL-3.0-or-later
// Draws missiles, each as a prop of one of the mod's meshes that points along +X.
#pragma once

#include <string>
#include <vector>

#include "openrac/mod.hpp"

#include "shared/missiles.hpp"

namespace rac3 {

class MissileProps {
public:
    explicit MissileProps(const char* mesh) : m_mesh(mesh) {}

    // Every missile where it is now. Those with no prop to be had fly on unseen.
    void draw(const openrac::Mod& mod, std::vector<Missile>& missiles) {
        for (Missile& m : missiles) {
            if (m.waiting()) continue;
            if (m.prop < 0) m.prop = take(mod);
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
    void release(const openrac::Mod& mod, const Missile& m) {
        if (m.prop < 0) return;
        mod.prop_hide(m.prop);
        m_free.push_back(m.prop);
    }

    // A new level: the port took every prop out with the last one. Making one now has the port read
    // the mesh here rather than at the first shot.
    void restart(const openrac::Mod& mod) {
        m_free.clear();
        m_refused = false;
        const int prop = take(mod);
        if (prop >= 0) m_free.push_back(prop);
    }

private:
    int take(const openrac::Mod& mod) {
        if (!m_free.empty()) {
            const int prop = m_free.back();
            m_free.pop_back();
            return prop;
        }
        const int prop = m_refused ? -1 : mod.prop_create(m_mesh);
        if (prop < 0 && !m_refused) {
            m_refused = true;  // said once a level, not for every missile
            mod.error(std::string("no more props of ") + m_mesh + ": some missiles will not be seen in this level");
        }
        return prop;
    }

    const char* m_mesh;
    std::vector<int> m_free;
    bool m_refused = false;
};

}  // namespace rac3
