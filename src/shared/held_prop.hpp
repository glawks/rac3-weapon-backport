// SPDX-License-Identifier: GPL-3.0-or-later
// A second model on the gun in the hero's hand, tinted by itself: the framework's own model of a
// weapon takes no tint. It is fixed to the hand the way the framework fixes its models there, so that
// the two move as one.
#pragma once

#include <array>
#include <string>

#include "openrac/mod.hpp"

namespace rac3 {

class HeldProp {
public:
    // Shows `mesh` until hide(), or changes it. `tint` is for all three colours. Clip and seconds are
    // what the gun's own model was given. Call it each tick.
    void show(const openrac::Mod& mod, const std::string& mesh, float scale, float tint, int clip, float seconds) {
        show(mod, mesh, scale, std::array<float, 3>{tint, tint, tint}, clip, seconds);
    }
    // The same with red, green and blue apart.
    void show(const openrac::Mod& mod, const std::string& mesh, float scale, const std::array<float, 3>& tint, int clip, float seconds) {
        if (mesh != m_mesh) {
            if (m_prop >= 0) mod.prop_remove(m_prop);
            m_prop = -1, m_refused = m_shown = false;
            m_mesh = mesh;
        }
        if (m_prop < 0) {
            if (m_refused) return;
            m_prop = mod.prop_create(mesh);
            if (m_prop < 0) {
                m_refused = true;  // said once a level
                mod.error("no prop for " + mesh + ": it will not be seen in this level");
                return;
            }
        }
        const float matrix[16] = {
            scale, 0.0f,  0.0f,  0.0f,  //
            0.0f,  scale, 0.0f,  0.0f,  //
            0.0f,  0.0f,  scale, 0.0f,  //
            0.0f,  0.0f,  0.0f,  1.0f,
        };
        const float colour[4] = {tint[0], tint[1], tint[2], 1.0f};
        // Posing takes it off the hand and is the only way to tint it, so it goes back at once.
        if (!mod.prop_pose(m_prop, matrix, colour, OPENRAC_PROP_OPAQUE) || !attach(mod, matrix)) {
            hide(mod);
            return;
        }
        mod.prop_animate(m_prop, clip, seconds, false);
        if (!m_shown) mod.prop_hide(m_prop, false);
        m_shown = true;
    }

    void hide(const openrac::Mod& mod) {
        if (m_prop >= 0 && m_shown) mod.prop_hide(m_prop);
        m_shown = false;
    }

    // A new level: the port took the prop out with the last one.
    void restart() {
        m_prop = -1, m_refused = m_shown = false;
        m_mesh.clear();
    }

private:
    static constexpr int kGrip = 56;  // the joint of his hand

    // To the attach point of the piece he holds, or to the joint when OpenRAC refuses that.
    bool attach(const openrac::Mod& mod, const float (&offset)[16]) const {
        int hero = mod.figure_slot(-1);
        if (hero < 0) {
            for (const openrac_moby& m : mod.moby_list()) {
                if (m.oclass != 0) continue;
                hero = m.slot;
                break;
            }
        }
        if (hero < 0) return false;
        openrac_held held{};
        held.size = sizeof held;
        if (mod.hero_held(held)) {
            for (int i = 0; i < held.count && i < OPENRAC_HELD_MAX; ++i) {
                if (held.pieces[i].slot != 0) continue;
                if (held.pieces[i].joint >= 0 &&
                    mod.prop_attach(m_prop, hero, held.pieces[i].joint, OPENRAC_ATTACH_HELD, offset)) {
                    return true;
                }
                break;
            }
        }
        return mod.prop_attach(m_prop, hero, kGrip, 0, offset);
    }

    std::string m_mesh;
    int m_prop = -1;
    bool m_refused = false, m_shown = false;
};

}  // namespace rac3
