// SPDX-License-Identifier: GPL-3.0-or-later
// The Rift Inducer in the running game.
#pragma once

#include <cstdint>

#include "shared/session.hpp"
#include "shared/weapon.hpp"
#include "weapons/rift_inducer/rift_inducer.hpp"

namespace rac3::rift_inducer {

class Play final : public Game, public Weapon {
public:
    explicit Play(Session& session) : m_session(session) {}

    // Registers it with the framework. Returns ORW_OK or ORW_E_*.
    std::int32_t add(BalanceMode mode) { return register_weapon(*m_session.framework, mode, *this, m_weapon); }

    void hide_stock_targeting() override { m_session.hero.hold_lancer_targeting(); }

    // It has nothing in the level yet.
    void leave_level() override {}
    void enter_level() override {}
    void tick() override {}

private:
    Session& m_session;
    std::uint32_t m_weapon = 0;  // the framework's handle
};

}  // namespace rac3::rift_inducer
