// SPDX-License-Identifier: GPL-3.0-or-later
// The Rift Inducer in the running game. Its shots and black holes are plain balls so far.
#pragma once

#include <cstdint>

#include "shared/props.hpp"
#include "shared/session.hpp"
#include "shared/weapon.hpp"
#include "weapons/rift_inducer/rift_inducer.hpp"
#include "weapons/rift_inducer/rifts.hpp"

namespace rac3::rift_inducer {

class Play final : public Game, public Weapon {
public:
    explicit Play(Session& session) : m_session(session), m_rifts(session.pal() ? kPal : kNtsc) {}

    // Registers it with the framework. Returns ORW_OK or ORW_E_*.
    std::int32_t add(BalanceMode mode) {
        return register_weapon(*m_session.framework, mode, *this, m_rifts, m_weapon);
    }

    void hide_stock_targeting() override { m_session.hero.hold_lancer_targeting(); }
    bool may_fire() override { return m_session.hero.may_fire(); }

    bool aim(Vec muzzle, Vec& from, Vec& along, Vec& up, Vec& side) override {
        if (!m_session.muzzle(muzzle, from, along)) return false;
        // RAC3's goes where his body faces, or in first person where the camera looks.
        View now;
        if (!m_session.hero.in_first_person()) {
            along = m_session.hero.forward();
        } else if (m_session.camera.view(now)) {
            along = now.forward;
        }
        up = m_session.hero.up();
        side = m_session.hero.side();
        return true;
    }

    void start_firing_pose() override { m_session.start_firing_pose(); }
    void hold_firing_pose() override { m_session.hero.hold_firing_pose(); }

    void leave_level() override { m_rifts.clear(); }
    void enter_level() override { m_balls.restart(m_session.mod); }

    void tick() override {
        m_rifts.tick(m_session.hero.position(), m_session.world,
                     [this](const Rift& r) { m_balls.give_back(m_session.mod, r.look); });
        for (Rift& r : m_rifts.all()) draw(r);
    }

private:
    // The shot is small and solid, and the hole a see-through ball as wide as RAC3's rings.
    void draw(Rift& r) {
        const openrac::Mod& mod = m_session.mod;
        if (r.look < 0) r.look = m_balls.take(mod);
        if (r.look < 0) return;
        const float size = r.flying() ? 0.15f : r.radius;
        if (size <= 0.0f) {
            mod.prop_hide(r.look);
            return;
        }
        const Vec at = r.position;
        const float matrix[16] = {size, 0, 0, 0, 0, size, 0, 0, 0, 0, size, 0, at.x, at.y, at.z, 1};
        const float shot[4] = {1.0f, 0.2f, 0.2f, 1.0f}, hole[4] = {0.5f, 0.2f, 1.0f, 0.5f};
        if (mod.prop_pose(r.look, matrix, r.flying() ? shot : hole, r.flying() ? OPENRAC_PROP_OPAQUE : OPENRAC_PROP_ALPHA)) {
            mod.prop_hide(r.look, false);
        } else {
            r.look = -1;  // the port took it out
        }
    }

    Session& m_session;
    std::uint32_t m_weapon = 0;  // the framework's handle
    Rifts m_rifts;
    Props m_balls{"assets/ball.glb"};
};

}  // namespace rac3::rift_inducer
