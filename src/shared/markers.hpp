// SPDX-License-Identifier: GPL-3.0-or-later
// Marks targets for the player, as RAC3's and RAC2's lock-on guns do: a green mark that turns, faces
// the camera and is smaller far away. The mark is our own mesh, flat across +X and 1 in radius.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "openrac/mod.hpp"

#include "shared/props.hpp"
#include "shared/targeting.hpp"

namespace rac3 {

class Markers {
public:
    explicit Markers(const char* mesh) : m_props(mesh) {}

    // One mark on each of `targets`, and none of the ones before.
    void draw(const openrac::Mod& mod, const std::vector<Candidate>& targets, float seconds) {
        openrac_camera camera{};
        const std::size_t count = targets.empty() || !mod.camera_view(camera) ? 0 : targets.size();
        while (m_shown.size() > count) {
            m_props.give_back(mod, m_shown.back());
            m_shown.pop_back();
        }
        if (count == 0) return;
        // UpdateLockOnWeapon and ryno_update turn it 2 degrees a tick of 60 a second.
        m_turn = std::remainder(m_turn + 2.0944f * seconds, 6.2831853f);
        const auto vec = [](const float(&v)[3]) { return Vec{v[0], v[1], v[2]}; };
        const Vec eye = vec(camera.eye);
        for (std::size_t i = 0; i < count; ++i) {
            if (i == m_shown.size()) {
                const int prop = m_props.take(mod);
                if (prop < 0) return;
                m_shown.push_back(prop);
            }
            const Vec to_eye = eye - targets[i].aim;
            const float distance = length(to_eye);
            const Vec front = unit(to_eye);
            // In front of the target, which would hide it, and smaller by as much as it is nearer.
            const float ahead = std::min(targets[i].radius, distance * 0.5f);
            const float near = distance > 0.0f ? 1.0f - ahead / distance : 1.0f;
            // The size falls with the distance as theirs does (0.9 - 0.65 * distance / 150).
            const float size = std::fabs(0.9f - distance / 150.0f * 0.65f) * near;
            const Vec side = turned(unit(cross(vec(camera.up), front), vec(camera.left)), front, m_turn);
            const Vec up = cross(front, side);
            const Vec at = targets[i].aim + front * ahead;
            const Vec x = front * size, y = side * size, z = up * size;
            const float matrix[16] = {
                x.x,  x.y,  x.z,  0.0f,  //
                y.x,  y.y,  y.z,  0.0f,  //
                z.x,  z.y,  z.z,  0.0f,  //
                at.x, at.y, at.z, 1.0f,
            };
            const float green[4] = {0.06f, 1.0f, 0.06f, 0.8f};
            if (mod.prop_pose(m_shown[i], matrix, green, OPENRAC_PROP_ADD)) mod.prop_hide(m_shown[i], false);
        }
    }

    void restart(const openrac::Mod& mod) {
        m_shown.clear();
        m_props.restart(mod);
    }

private:
    Props m_props;
    std::vector<int> m_shown;
    float m_turn = 0.0f;
};

}  // namespace rac3
