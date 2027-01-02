// SPDX-License-Identifier: GPL-3.0-or-later
// OpenRAC's two calls around the game's own code that only one place in a mod can take: around each moby's update, and
// at each hit the game posts. src/mod.cpp takes them as it is loaded; a weapon that needs them says so here.
#pragma once

#include <cstdint>

namespace rac3 {

class Gate {
public:
    class User {
    public:
        virtual ~User() = default;
        virtual void before_update(int slot) = 0;
        virtual void after_update(int slot) = 0;
        // `victim` and `request` are addresses in the game's memory. True to keep the hit from the game.
        virtual bool hit(std::uint32_t victim, std::uint32_t request) = 0;
    };

    // Nobody is asked while there is no user.
    void use(User* user) { m_user = user; }
    bool updates = false, hits = false;  // whether OpenRAC let this mod have them

    void before_update(int slot) {
        if (m_user != nullptr) m_user->before_update(slot);
    }
    void after_update(int slot) {
        if (m_user != nullptr) m_user->after_update(slot);
    }
    bool hit(std::uint32_t victim, std::uint32_t request) { return m_user != nullptr && m_user->hit(victim, request); }

private:
    User* m_user = nullptr;
};

}  // namespace rac3
