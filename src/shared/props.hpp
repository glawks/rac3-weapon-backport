// SPDX-License-Identifier: GPL-3.0-or-later
// Props of one of the mod's meshes, used again and again. OpenRAC has 256 at once for all mods, the
// framework's guns in hand among them, so one mesh takes no more than kMost and idle ones go back.
#pragma once

#include <string>
#include <utility>
#include <vector>

#include "openrac/mod.hpp"

namespace rac3 {

class Props {
public:
    explicit Props(std::string mesh) : m_mesh(std::move(mesh)) {}

    static constexpr int kMost = 48;          // three volleys of 16
    static constexpr std::size_t kIdle = 4;

    // -1 when there is none to be had.
    int take(const openrac::Mod& mod) {
        if (!m_free.empty()) {
            const int prop = m_free.back();
            m_free.pop_back();
            return prop;
        }
        if (m_refused || m_made == kMost) return -1;
        const int prop = mod.prop_create(m_mesh);
        if (prop >= 0) {
            ++m_made;
        } else {
            m_refused = true;  // said once a level, not for every one
            mod.error("no more props of " + m_mesh + ": some will not be seen in this level");
        }
        return prop;
    }

    // Out of sight until it is taken again, or gone when enough are idle.
    void give_back(const openrac::Mod& mod, int prop) {
        if (prop < 0) return;
        if (m_free.size() >= kIdle && mod.prop_remove(prop)) {
            --m_made;
            return;
        }
        mod.prop_hide(prop);
        m_free.push_back(prop);
    }

    // A new level: the port took every prop out with the last one. Making one now has the port read
    // the mesh here rather than when it is first needed.
    void restart(const openrac::Mod& mod) {
        m_free.clear();
        m_made = 0;
        m_refused = false;
        give_back(mod, take(mod));
    }

private:
    std::string m_mesh;
    std::vector<int> m_free;
    int m_made = 0;  // idle ones too
    bool m_refused = false;
};

}  // namespace rac3
