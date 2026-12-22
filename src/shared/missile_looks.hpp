// SPDX-License-Identifier: GPL-3.0-or-later
// Draws missiles: the body, the glow behind it, and the ribbon it pulls along. The glow and the
// ribbon are RAC3's func_L01_00409B08 and func_L01_003DE510.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "openrac/mod.hpp"

#include "shared/missile_style.hpp"
#include "shared/missiles.hpp"
#include "shared/props.hpp"
#include "shared/random.hpp"

namespace rac3 {

class MissileLooks {
public:
    // Every missile where it is now, seen from `eye`, in the style of its level: `styles` has one
    // for each. A part with no prop to be had is not seen.
    void draw(const openrac::Mod& mod, std::vector<Missile>& missiles, const std::vector<MissileStyle>& styles, Vec eye,
              float seconds) {
        for (Missile& m : missiles) {
            if (m.waiting() || m.level >= styles.size()) continue;
            const MissileStyle& style = styles[m.level];
            if (m.look < 0) start(m, style);
            Look& look = m_looks[static_cast<std::size_t>(m.look)];
            // Each point goes a fifth of the way to the one ahead of it, 50 times a second.
            const float part = 1.0f - std::pow(0.8f, seconds * 50.0f);
            for (std::size_t i = 3; i > 0; --i) look.trail[i] = look.trail[i] + (look.trail[i - 1] - look.trail[i]) * part;
            look.trail[0] = m.before;
            ++look.ticks;
            draw_body(mod, m, style, look);
            if (look.ticks < 4) continue;  // RAC3 holds these back too
            draw_glow(mod, m, style, look, eye);
            draw_ribbon(mod, style, look, eye);
        }
    }

    // The missile is over: its props wait for the next one.
    void release(const openrac::Mod& mod, const Missile& m) {
        if (m.look < 0) return;
        Look& look = m_looks[static_cast<std::size_t>(m.look)];
        props(look.style.body).give_back(mod, look.body);
        props(look.style.glow).give_back(mod, look.glow);
        props(look.style.ribbon).give_back(mod, look.ribbon);
        look = Look{};
        m_free.push_back(m.look);
    }

    // A new level: the port took every prop out with the last one.
    void restart(const openrac::Mod& mod, const std::vector<MissileStyle>& styles) {
        m_looks.clear();
        m_free.clear();
        m_props.clear();
        for (const MissileStyle& s : styles) {
            for (const std::string* mesh : {&s.body, &s.glow, &s.ribbon}) {
                if (!mesh->empty() && m_props.count(*mesh) == 0) props(*mesh).restart(mod);
            }
        }
    }

private:
    struct Look {
        MissileStyle style;
        int body = -1, glow = -1, ribbon = -1;  // props
        std::array<Vec, 4> trail;               // the points the ribbon goes through
        int ticks = 0;
    };

    Props& props(const std::string& mesh) { return m_props.try_emplace(mesh, mesh).first->second; }

    void start(Missile& m, const MissileStyle& style) {
        if (m_free.empty()) {
            m.look = static_cast<int>(m_looks.size());
            m_looks.emplace_back();
        } else {
            m.look = m_free.back();
            m_free.pop_back();
        }
        Look& look = m_looks[static_cast<std::size_t>(m.look)];
        look.style = style;
        look.trail.fill(m.before);
    }

    // Shows prop `prop` of `mesh`, taking one first if it has none. `tint` null: as the mesh is.
    void show(const openrac::Mod& mod, const std::string& mesh, int& prop, const float (&matrix)[16], const float* tint) {
        if (mesh.empty()) return;
        if (prop < 0) prop = props(mesh).take(mod);
        if (prop < 0) return;
        if (tint == nullptr ? mod.prop_pose(prop, matrix) : mod.prop_pose(prop, matrix, tint, OPENRAC_PROP_ADD)) {
            mod.prop_hide(prop, false);
        } else {
            prop = -1;  // the port took it out
        }
    }

    void draw_body(const openrac::Mod& mod, const Missile& m, const MissileStyle& style, Look& look) {
        const Vec x = m.forward * style.body_scale, y = m.side * style.body_scale, z = m.up * style.body_scale;
        const float matrix[16] = {
            x.x,          x.y,          x.z,          0.0f,  //
            y.x,          y.y,          y.z,          0.0f,  //
            z.x,          z.y,          z.z,          0.0f,  //
            m.position.x, m.position.y, m.position.z, 1.0f,
        };
        show(mod, style.body, look.body, matrix, nullptr);
    }

    void draw_glow(const openrac::Mod& mod, const Missile& m, const MissileStyle& style, Look& look, Vec eye) {
        const Vec behind = m.position - m.forward * style.glow_behind;
        const Vec x = unit(eye - behind);
        const float size = m_random.between(0.3f, 0.4f);
        const Vec flat = unit(cross({0.0f, 0.0f, 1.0f}, x), {0.0f, 1.0f, 0.0f});
        const Vec y = turned(flat, x, m_random.between(-3.1415927f, 3.1415927f)), z = cross(x, y);
        const Vec at = behind + x * 0.25f;
        const float matrix[16] = {
            x.x * size, x.y * size, x.z * size, 0.0f,  //
            y.x * size, y.y * size, y.z * size, 0.0f,  //
            z.x * size, z.y * size, z.z * size, 0.0f,  //
            at.x,       at.y,       at.z,       1.0f,
        };
        const float tint[4] = {1.0f, 1.0f, 1.0f, m_random.between(0.5f, 1.0f)};
        show(mod, style.glow, look.glow, matrix, tint);
    }

    void draw_ribbon(const openrac::Mod& mod, const MissileStyle& style, Look& look, Vec eye) {
        if (style.ribbon.empty()) return;
        const Vec from = look.trail[0];
        const float place[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, from.x, from.y, from.z, 1};
        const float tint[4] = {1.0f, 1.0f, 1.0f, 1.0f};
        show(mod, style.ribbon, look.ribbon, place, tint);
        if (look.ribbon < 0) return;
        // Each joint has the edge at one point: across the way to the next, and to the eye.
        float joints[4 * 16];
        float half = style.ribbon_half;
        Vec along = {1.0f, 0.0f, 0.0f};
        for (std::size_t i = 0; i < 4; ++i) {
            half *= 0.7f;
            const Vec here = look.trail[i];
            if (i < 3) along = unit(look.trail[i + 1] - here, along);
            const Vec y = unit(cross(eye - here, along), {0.0f, 0.0f, 1.0f}), z = cross(along, y), at = here - from;
            const float joint[16] = {
                along.x,    along.y,    along.z,    0.0f,  //
                y.x * half, y.y * half, y.z * half, 0.0f,  //
                z.x,        z.y,        z.z,        0.0f,  //
                at.x,       at.y,       at.z,       1.0f,
            };
            std::copy(joint, joint + 16, joints + 16 * i);
        }
        mod.prop_set_skin(look.ribbon, joints, 4);
    }

    std::map<std::string, Props> m_props;
    std::vector<Look> m_looks;
    std::vector<int> m_free;
    Random m_random{5};
};

}  // namespace rac3
