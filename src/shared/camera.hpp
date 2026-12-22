// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2's camera, from where its own guns read it (SpawnAimedProjectile in rac2-decomp's
// L00_004096B0-g8.c). The SDK's camera_view has no RAC2 form: it always answers no there.
#pragma once

#include <cmath>
#include <cstdint>

#include "openrac/mod.hpp"

#include "shared/vec.hpp"

namespace rac3 {

struct View {
    Vec eye, forward, left, up;  // the last three are unit vectors
};

class Camera {
public:
    explicit Camera(const openrac::Mod& mod) : m_mod(mod) {
        // g_camera_l00_position and g_cam_follow_matrix. Each disc's place for them is in OpenRAC's
        // release_names.json.
        const bool pal = mod.version() == "pal", ntsc2 = mod.version() == "ntsc2";
        m_eye = pal ? 0x001B8E00 : ntsc2 ? 0x001B8D40 : 0x001B8DC0;
        m_axes = pal ? 0x001B9030 : ntsc2 ? 0x001B8F70 : 0x001B8FF0;
    }

    // False when what is there is no camera.
    bool view(View& out) {
        const openrac::gaddr axes = m_mod.relocate_level(0, m_axes);
        out = {vec(m_mod.relocate_level(0, m_eye)), vec(axes), vec(axes + 0x10), vec(axes + 0x20)};
        const auto is_unit = [](Vec v) { return std::fabs(length(v) - 1.0f) < 0.01f; };
        if (is_unit(out.forward) && is_unit(out.left) && is_unit(out.up) && std::isfinite(length(out.eye))) return true;
        if (!m_warned) {
            m_warned = true;
            m_mod.error("the game's camera is not where this mod expects it: no target marks, and no first person aim");
        }
        return false;
    }

private:
    Vec vec(openrac::gaddr at) const {
        const openrac::Memory memory = m_mod.memory();
        return {memory.read<float>(at), memory.read<float>(at + 4), memory.read<float>(at + 8)};
    }

    const openrac::Mod& m_mod;
    openrac::gaddr m_eye, m_axes;
    bool m_warned = false;
};

}  // namespace rac3
