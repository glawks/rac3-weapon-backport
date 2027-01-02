// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2's crates while a weapon draws them in. One is held still, moved and put away as RAC2's own
// moby_finish_release_child does: RAC3's Rift Inducer and Suck Cannon use the same routine
// (func_L01_0033D0E8).
#pragma once

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <vector>

#include "openrac/mod.hpp"

#include "shared/game_world.hpp"
#include "shared/pose.hpp"
#include "shared/world.hpp"

namespace rac3 {

class Crates {
public:
    Crates(const openrac::Mod& mod, const GameWorld& world) : m_mod(mod), m_world(world) {}

    // The Inferno crate, which neither of RAC3's two takes.
    bool inferno(Target crate) const { return type(m_world.address(crate.slot)) == 0x1F8; }
    // Nor what could neither be broken nor moved before.
    bool may_take(Target crate) const {
        return !inferno(crate) && std::none_of(m_stubborn.begin(), m_stubborn.end(), [&](Target t) {
                   return t.slot == crate.slot && t.identity == crate.identity;
               });
    }

    // Whether put() would work: it is one of those, and whole.
    bool movable(Target crate) const {
        const std::uint32_t at = m_world.address(crate.slot);
        return at != 0 && m_world.identity(at) == crate.identity && whole(at);
    }

    // Holds it still from the first time on, and moves it. False when it broke or is no crate.
    bool put(Target crate, const Pose& pose) {
        const std::uint32_t at = m_world.address(crate.slot);
        if (at == 0 || m_world.identity(at) != crate.identity || !whole(at)) return false;
        const auto known = std::find_if(m_held.begin(), m_held.end(), [&](const Held& h) { return h.crate.slot == crate.slot; });
        if (known == m_held.end() || known->crate.identity != crate.identity) {
            if (known != m_held.end()) m_held.erase(known);
            m_held.push_back({crate, m_world.pose(at).scale});
            leave_stack(at);
        }
        write<std::uint16_t>(at + kFlags, read<std::uint16_t>(at + kFlags) | kStill);
        m_world.put(at, pose);
        return true;
    }

    void swallow(Target crate) {
        const auto held = std::find_if(m_held.begin(), m_held.end(), [&](const Held& h) {
            return h.crate.slot == crate.slot && h.crate.identity == crate.identity;
        });
        const std::uint32_t at = m_world.address(crate.slot);
        if (held == m_held.end()) {  // it broke when it was taken, or should have
            if (at != 0 && m_world.identity(at) == crate.identity && read<std::uint32_t>(at + 0x98) != 0) m_stubborn.push_back(crate);
            return;
        }
        const float scale = held->scale;
        m_held.erase(held);
        if (at == 0 || m_world.identity(at) != crate.identity || !whole(at)) return;
        const auto vars = read<std::uint32_t>(at + kVars);
        write<std::uint8_t>(at + 0xA8, 0xFF);  // the hit that waits for it
        write<std::uint32_t>(at + 0x98, 0);
        write<std::uint16_t>(at + kFlags, (read<std::uint16_t>(at + kFlags) & ~(kStill | 0x1000) & 0xFFFF) | 0x41);
        write<std::uint8_t>(at + kState, 6);     // waits to come back
        write<std::uint8_t>(vars + 0xC8, 1);
        write<std::uint8_t>(vars + 0xC9, 0xFF);  // never
        m_world.put(at, {m_world.vec(at + 0x10), {}, scale});
    }

    void clear() {
        m_held.clear();
        m_stubborn.clear();
    }

private:
    struct Held {
        Target crate;
        float scale;  // its own
    };
    static constexpr std::uint32_t kState = 0x20, kFlags = 0x34, kVars = 0x68;                // in a moby
    static constexpr std::uint32_t kAbove = 0xA0, kBelow = 0xA4, kStackFlags = 0xAC;          // in a crate's own data
    static constexpr std::uint32_t kStill = 2;

    template <class T>
    T read(std::uint32_t at) const {
        return m_mod.memory().read<T>(at);
    }
    template <class T>
    void write(std::uint32_t at, std::uint32_t value) const {
        m_mod.memory().write(at, static_cast<T>(value));
    }

    std::uint16_t type(std::uint32_t moby) const { return read<std::uint16_t>(moby + 0xAA); }
    // One of the classes CrateUpdate runs, not broken (3) nor away (6).
    bool whole(std::uint32_t at) const {
        constexpr std::uint16_t kTypes[] = {0x1F4, 0x1F5, 0x1F6, 0x1F9, 0x1FF, 0x200};
        const auto state = read<std::uint8_t>(at + kState);
        return std::find(std::begin(kTypes), std::end(kTypes), type(at)) != std::end(kTypes) &&
               GameWorld::in_memory(read<std::uint32_t>(at + kVars)) && state != 3 && state < 6;
    }

    // As DestroyCrate does, so that those above it fall and those below forget it.
    void leave_stack(std::uint32_t at) const {
        const auto vars = read<std::uint32_t>(at + kVars);
        const auto above = data_of(read<std::uint32_t>(vars + kAbove)), below = data_of(read<std::uint32_t>(vars + kBelow));
        if (above != 0) {
            write<std::uint32_t>(above + kBelow, read<std::uint32_t>(vars + kBelow));
            write<std::uint32_t>(above + kStackFlags, read<std::uint32_t>(above + kStackFlags) | 0x24);
        }
        if (below != 0) {
            write<std::uint32_t>(below + kAbove, read<std::uint32_t>(vars + kAbove));
            write<std::uint32_t>(below + kStackFlags, read<std::uint32_t>(below + kStackFlags) | 0x24);
        }
        write<std::uint32_t>(vars + kAbove, 0);
        write<std::uint32_t>(vars + kBelow, 0);
    }
    std::uint32_t data_of(std::uint32_t moby) const {
        if (!GameWorld::in_memory(moby)) return 0;
        const auto vars = read<std::uint32_t>(moby + kVars);
        return GameWorld::in_memory(vars) ? vars : 0;
    }

    const openrac::Mod& m_mod;
    const GameWorld& m_world;
    std::vector<Held> m_held;
    std::vector<Target> m_stubborn;
};

}  // namespace rac3
