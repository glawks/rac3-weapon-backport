// SPDX-License-Identifier: GPL-3.0-or-later
// Draws rays of light from one point: a flat mesh along +X, 1 long, turned to face the camera.
#pragma once

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "openrac/mod.hpp"

#include "shared/props.hpp"
#include "shared/vec.hpp"

namespace rac3 {

class RayProps {
public:
    explicit RayProps(std::string mesh) : m_props(std::move(mesh)) {}

    // From the next restart() on.
    void use(std::string mesh) { m_props = Props(std::move(mesh)); }

    // One ray along each of `ways` (unit vectors), and none of the ones before.
    void draw(const openrac::Mod& mod, Vec from, const std::vector<Vec>& ways, float length, Vec eye,
              const float (&colour)[4]) {
        while (m_shown.size() > ways.size()) {
            m_props.give_back(mod, m_shown.back());
            m_shown.pop_back();
        }
        const Vec view = unit(eye - from);
        for (std::size_t i = 0; i < ways.size(); ++i) {
            if (i == m_shown.size()) {
                const int prop = m_props.take(mod);
                if (prop < 0) return;
                m_shown.push_back(prop);
            }
            const Vec x = ways[i] * length;
            const Vec y = unit(cross(ways[i], view), {0.0f, 0.0f, 1.0f}), z = cross(ways[i], y);
            const float matrix[16] = {
                x.x,    x.y,    x.z,    0.0f,  //
                y.x,    y.y,    y.z,    0.0f,  //
                z.x,    z.y,    z.z,    0.0f,  //
                from.x, from.y, from.z, 1.0f,
            };
            if (mod.prop_pose(m_shown[i], matrix, colour, OPENRAC_PROP_ADD)) mod.prop_hide(m_shown[i], false);
        }
    }

    void restart(const openrac::Mod& mod) {
        m_shown.clear();
        m_props.restart(mod);
    }

private:
    Props m_props;
    std::vector<int> m_shown;
};

}  // namespace rac3
