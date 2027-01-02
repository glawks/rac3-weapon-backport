// SPDX-License-Identifier: GPL-3.0-or-later
// How an infected enemy is made to go for another one in RAC2, whose enemies know nobody but the hero. While the game
// updates such an enemy, or a shot it made, the hero stands where its prey is, as OpenRAC's own stand-in for a second
// player has it in the first game. Right after that he is back to the last byte. What it then does to him, its prey
// gets, as a hit of the Infector's.
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "openrac/mod.hpp"

#include "shared/gate.hpp"
#include "shared/session.hpp"
#include "weapons/infector/infection.hpp"

namespace rac3::infector {

class Turning final : public Gate::User {
public:
    Turning(Session& session, const Infections& infections) : m_session(session), m_infections(infections) {}

    void setup(std::uint32_t weapon, float bite) { m_weapon = weapon, m_bite = bite; }

    // Each tick, after the infections': who is turned in the game's next one.
    void prepare() {
        m_turned.clear();
        std::vector<Shot> left;
        for (Shot s : m_shots) {
            if (--s.left > 0 && alive(s.slot) && m_session.world.identity(m_session.world.address(s.slot)) == s.identity) left.push_back(s);
        }
        m_shots = std::move(left);
        for (const Infected& i : m_infections.all()) {
            for (const int slot : m_session.enemies.slots(i.enemy)) m_turned[slot] = {i.enemy, i.prey};
        }
        for (const Shot& s : m_shots) {
            const Infected* const owner = m_infections.find(s.owner);
            m_turned.emplace(s.slot, Turned{s.owner, owner != nullptr ? owner->prey : s.prey});
        }
        if (m_turned.empty()) {
            m_session.gate.use(nullptr);
        } else {
            m_session.gate.use(this);
        }
    }

    void clear() {
        // The level is gone, and what was kept of the hero with it.
        m_standing = false;
        m_turned.clear();
        m_shots.clear();
        m_session.gate.use(nullptr);
    }

    void before_update(int slot) override {
        back();  // never left standing, whatever became of the last one
        const auto found = m_turned.find(slot);
        if (found == m_turned.end() || !found->second.prey || !m_session.playing()) return;
        stand_in(slot, found->second);
    }

    void after_update(int slot) override {
        if (!m_standing || slot != m_slot) return;
        back();
        remember_shots(slot);
    }

    bool hit(std::uint32_t victim, std::uint32_t request) override {
        if (m_turned.empty() || !GameWorld::in_memory(request)) return false;
        const openrac::Memory memory = m_session.mod.memory();
        const auto attacker = memory.read<std::uint32_t>(request + 0x10);
        const int from = GameWorld::in_memory(attacker) ? m_session.mod.moby_slot_of(attacker) : -1;
        auto by = m_turned.find(from);
        // Some hits name nobody.
        if (by == m_turned.end() && m_standing && from < 0) by = m_turned.find(m_slot);
        if (by == m_turned.end()) return false;
        int to = m_session.mod.moby_slot_of(victim);
        if (victim == m_session.hero.body()) {
            if (!m_standing) return false;  // a shot that was after somebody else may still meet him
            to = by->second.prey.slot;
        } else if (!m_session.world.is_enemy(victim) || m_session.enemies.whole(to).slot == by->second.self.slot) {
            return false;
        }
        const float damage = memory.read<float>(request + 0x1C) * m_bite;
        const std::uint32_t target = m_session.world.address(to);
        if (to < 0 || target == 0 || !(damage > 0.0f) || m_session.world.still(target)) return true;
        const Vec place = from >= 0 ? m_session.world.vec(attacker + 0x10) : m_session.world.vec(target + 0x10);
        const Vec push = unit(m_session.world.vec(target + 0x10) - place, {0.0f, 0.0f, 1.0f});
        m_session.post(m_weapon, place, {to, kHit, damage, push});
        return true;
    }

private:
    static constexpr std::uint32_t kHit = 0x10000;             // hits enemies
    static constexpr std::uint32_t kHeroSize = 0x2540, kMobySize = 0x100;
    static constexpr std::uint32_t kBounds = 0xA4;             // in a moby: its place in the collision grid
    static constexpr std::array<std::uint32_t, 3> kPlaces = {0x80, 0xD0, 0xE0};  // in the hero's record: him, the ground, his chest
    static constexpr int kShotLasts = 600;                     // ticks
    static constexpr std::size_t kMostShots = 64;

    struct Turned {
        Target self, prey;
    };
    struct Shot {
        int slot = -1;
        std::uint32_t identity = 0;
        Target owner, prey;
        int left = 0;
    };

    bool alive(int slot) const {
        const std::uint32_t at = m_session.world.address(slot);
        return at != 0 && m_session.mod.memory().read<std::uint8_t>(at + 0x20) < 0x80;
    }

    void stand_in(int slot, const Turned& turned) {
        const openrac::Memory memory = m_session.mod.memory();
        const std::uint32_t body = m_session.hero.body(), record = hero_address(m_session.mod.version());
        const std::uint32_t prey = m_session.world.address(turned.prey.slot);
        if (body == 0 || record == 0 || prey == 0 || !alive(turned.prey.slot) || m_session.world.identity(prey) != turned.prey.identity) return;
        m_before = live();
        m_record = memory.read<std::array<std::uint8_t, kHeroSize>>(record);
        m_moby = memory.read<std::array<std::uint8_t, kMobySize>>(body);
        m_body = body, m_slot = slot, m_standing = true;
        const Vec step = m_session.world.vec(prey + 0x10) - m_session.hero.position();
        for (const std::uint32_t place : kPlaces) put(record + place, m_session.world.vec(record + place) + step);
        Pose pose = m_session.world.pose(body);
        pose.place = pose.place + step;
        m_session.world.put(body, pose);
    }

    // The hero as he was.
    void back() {
        if (!m_standing) return;
        m_standing = false;
        const openrac::Memory memory = m_session.mod.memory();
        memory.write(hero_address(m_session.mod.version()), m_record);
        // Out of the grid where he stood in, by what it says there, and back in where he is.
        const auto bounds = memory.read<std::uint32_t>(m_body + kBounds);
        memory.write(m_body, m_moby);
        memory.write(m_body + kBounds, bounds);
        m_session.world.put(m_body, m_session.world.pose(m_body));
        const auto now = memory.read<std::uint32_t>(m_body + kBounds);
        memory.write(m_body, m_moby);
        memory.write(m_body + kBounds, now);
    }

    void put(std::uint32_t at, Vec v) const {
        const float place[3] = {v.x, v.y, v.z};
        m_session.mod.memory().write(at, place);
    }

    std::unordered_map<int, std::uint32_t> live() const {
        std::unordered_map<int, std::uint32_t> all;
        for (const openrac_moby& m : m_session.mod.moby_list()) {
            if (m.slot < 0 || (m.flags & OPENRAC_MOBY_DEAD) != 0 || m.state >= 0x80) continue;
            const std::uint32_t at = m_session.world.address(m.slot);
            if (at != 0) all.emplace(m.slot, m_session.world.identity(at));
        }
        return all;
    }

    // What the one in `slot` has made in its update: its shots, as far as anyone can tell.
    void remember_shots(int slot) {
        const auto owner = m_turned.find(slot);
        if (owner == m_turned.end()) return;
        const Turned by = owner->second;
        for (const auto& [made, identity] : live()) {
            const auto before = m_before.find(made);
            if ((before != m_before.end() && before->second == identity) || m_shots.size() >= kMostShots) continue;
            const std::uint32_t at = m_session.world.address(made);
            const auto kind = m_session.mod.memory().read<std::uint16_t>(at + 0xAA);
            const bool bolt = kind >= 0x0D && kind <= 0x13;
            if (bolt || m_session.world.is_enemy(at) || m_session.world.is_breakable(at)) continue;
            m_shots.push_back({made, identity, by.self, by.prey, kShotLasts});
            m_turned.emplace(made, by);
        }
    }

    Session& m_session;
    const Infections& m_infections;
    std::uint32_t m_weapon = 0;
    float m_bite = 1.0f;
    std::unordered_map<int, Turned> m_turned;  // by slot
    std::vector<Shot> m_shots;

    bool m_standing = false;
    int m_slot = -1;
    std::uint32_t m_body = 0;
    std::array<std::uint8_t, kHeroSize> m_record{};
    std::array<std::uint8_t, kMobySize> m_moby{};
    std::unordered_map<int, std::uint32_t> m_before;
};

}  // namespace rac3::infector
