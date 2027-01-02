// SPDX-License-Identifier: GPL-3.0-or-later
// OpenRAC's two calls around the game's own code that only one place in a mod can take: around each moby's update, and
// at each hit the game posts. src/mod.cpp takes them as it is loaded; a weapon that needs them says so here.
#pragma once

#include <algorithm>
#include <cstdint>
#include <vector>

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

    // Each of the users is asked from take() to leave(), the last one innermost. Not to be called from a User's own calls.
    void take(User* user) {
        if (std::find(m_users.begin(), m_users.end(), user) == m_users.end()) m_users.push_back(user);
    }
    void leave(User* user) { m_users.erase(std::remove(m_users.begin(), m_users.end(), user), m_users.end()); }
    bool updates = false, hits = false;  // whether OpenRAC let this mod have them

    void before_update(int slot) {
        for (User* const u : m_users) u->before_update(slot);
    }
    void after_update(int slot) {
        for (auto u = m_users.rbegin(); u != m_users.rend(); ++u) (*u)->after_update(slot);
    }
    bool hit(std::uint32_t victim, std::uint32_t request) {
        return std::any_of(m_users.begin(), m_users.end(), [&](User* u) { return u->hit(victim, request); });
    }

private:
    std::vector<User*> m_users;
};

}  // namespace rac3
