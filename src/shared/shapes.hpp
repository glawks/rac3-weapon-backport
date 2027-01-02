// SPDX-License-Identifier: GPL-3.0-or-later
// The bodies of what flies: a prop for each shot, for as long as it is there.
#pragma once

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "openrac/mod.hpp"

#include "shared/props.hpp"
#include "shared/vec.hpp"

namespace rac3 {

class Shapes {
public:
    explicit Shapes(const std::string& mesh) : m_props(mesh) {}

    // Between begin() and end(), once a tick for each: `x`, `y` and `z` are its axes, as long as it is to be scaled.
    void begin() {
        for (Shown& s : m_shown) s.here = false;
    }
    // Below 1 of `opacity` what is behind it shines through.
    void show(const openrac::Mod& mod, std::uint32_t id, Vec at, Vec x, Vec y, Vec z, float opacity = 1.0f, Vec colour = {1.0f, 1.0f, 1.0f}) {
        const float tint[4] = {colour.x, colour.y, colour.z, opacity};
        pose(mod, id, at, x, y, z, opacity < 1.0f ? tint : nullptr, OPENRAC_PROP_ALPHA);
    }
    // In another colour: each part of it is multiplied by red, green and blue. `adds` has it add its light to what is behind.
    void tinted(const openrac::Mod& mod, std::uint32_t id, Vec at, Vec x, Vec y, Vec z, Vec colour, bool adds) {
        const float tint[4] = {colour.x, colour.y, colour.z, 1.0f};
        pose(mod, id, at, x, y, z, tint, adds ? OPENRAC_PROP_ADD : OPENRAC_PROP_OPAQUE);
    }
    // After either of them: how far along a movement of its mesh it is.
    void move(const openrac::Mod& mod, std::uint32_t id, int clip, float seconds) {
        const auto known = std::find_if(m_shown.begin(), m_shown.end(), [&](const Shown& s) { return s.id == id; });
        if (known != m_shown.end() && known->prop >= 0) mod.prop_animate(known->prop, clip, seconds, false);
    }
    // Those not shown since begin() are gone.
    void end(const openrac::Mod& mod) {
        for (const Shown& s : m_shown) {
            if (!s.here) m_props.give_back(mod, s.prop);
        }
        m_shown.erase(std::remove_if(m_shown.begin(), m_shown.end(), [](const Shown& s) { return !s.here; }), m_shown.end());
    }

    // A new level: the port took every prop out with the last one.
    void forget() { m_shown.clear(); }
    void restart(const openrac::Mod& mod) {
        m_shown.clear();
        m_props.restart(mod);
    }

private:
    struct Shown {
        std::uint32_t id;
        int prop;
        bool here;
    };

    // `tint` may be null.
    void pose(const openrac::Mod& mod, std::uint32_t id, Vec at, Vec x, Vec y, Vec z, const float* tint, std::uint32_t blend) {
        auto known = std::find_if(m_shown.begin(), m_shown.end(), [&](const Shown& s) { return s.id == id; });
        if (known == m_shown.end()) known = m_shown.insert(m_shown.end(), Shown{id, m_props.take(mod), true});
        known->here = true;
        if (known->prop < 0) return;
        const float matrix[16] = {
            x.x,  x.y,  x.z,  0.0f,  //
            y.x,  y.y,  y.z,  0.0f,  //
            z.x,  z.y,  z.z,  0.0f,  //
            at.x, at.y, at.z, 1.0f,
        };
        if (tint != nullptr ? mod.prop_pose(known->prop, matrix, tint, blend) : mod.prop_pose(known->prop, matrix)) {
            mod.prop_hide(known->prop, false);
        } else {
            known->prop = -1;  // the port took it out
        }
    }

    Props m_props;
    std::vector<Shown> m_shown;
};

}  // namespace rac3
