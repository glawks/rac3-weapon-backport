// SPDX-License-Identifier: GPL-3.0-or-later
// What makes a standing shield stop enemies' shots in RAC2, and nothing else.
//
// RAC3's shields have a collision mesh that only the lines of enemies' shots see: each such shot switches it on around
// its own test (moby_list_coll_on and moby_list_coll_off in rac3-decomp). RAC2's shots know nothing of it. So each shield
// has a hidden moby of its own with such a mesh, which is there only while the game updates an enemy's shot
// (Gate, which src/mod.cpp takes). The shot then meets it as it would any wall, and goes off there by itself.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "openrac/mod.hpp"

#include "shared/gate.hpp"
#include "shared/session.hpp"
#include "weapons/holo_shield/shields.hpp"
#include "weapons/holo_shield/sides.hpp"

namespace rac3::holo_shield {

class Barrier final : public Gate::User {
public:
    explicit Barrier(Session& session) : m_session(session), m_result(session.mod.version() == "ntsc2" ? 0x001BAF00 : 0x001BAF80) {}

    // Each tick, after the shields': the game's next one meets them where they are now.
    void stand(const std::vector<Shield>& shields) {
        for (const Target& t : m_ended) {
            const std::uint32_t at = m_session.world.address(t.slot);
            if (at != 0 && m_session.world.identity(at) == t.identity) m_session.mod.moby_kill(t.slot);
        }
        m_ended.clear();
        for (Wall& w : m_walls) w.here = false;
        for (const Shield& s : shields) {
            if (!s.whole()) continue;
            auto known = std::find_if(m_walls.begin(), m_walls.end(), [&](const Wall& w) { return w.side.id == s.id; });
            if (known == m_walls.end()) known = m_walls.insert(m_walls.end(), made(s));
            known->here = true;
            known->side = {s.id, s.at, s.x, s.y, s.z, kRim * s.width, kRim * s.height};
            place(*known, s);
        }
        for (const Wall& w : m_walls) {
            if (!w.here && address(w) != 0) m_session.mod.moby_kill(w.slot);
        }
        m_walls.erase(std::remove_if(m_walls.begin(), m_walls.end(), [](const Wall& w) { return !w.here; }), m_walls.end());
        if (m_walls.empty()) {
            m_shots.clear();
            m_session.gate.leave(this);
            return;
        }
        look();
        m_session.gate.take(this);
    }

    // The shields that have been hit since this was asked last.
    std::vector<std::uint32_t> take_hits() {
        std::vector<std::uint32_t> all;
        all.swap(m_hits);
        return all;
    }

    // The level is gone, and the mobys with it.
    void forget() {
        m_walls.clear(), m_shots.clear(), m_hits.clear(), m_enemies.clear(), m_ended.clear();
        m_updating = -1;
        m_session.gate.leave(this);
    }

    // ---- for the gate ----

    void before_update(int slot) override {
        close();  // never left standing, whatever became of the last one
        if (!m_session.playing()) return;
        const std::uint32_t at = m_session.world.address(slot);
        if (at == 0) return;
        m_updating = slot;
        m_from = m_session.world.vec(at + 0x10);
        m_creature = m_session.world.is_enemy(at);
        if (m_creature || !is_shot(slot, at)) return;
        const openrac::Memory memory = m_session.mod.memory();
        for (const Wall& w : m_walls) {
            if (const std::uint32_t wall = address(w)) memory.write(wall + kCollision, memory.read<std::uint32_t>(wall + kOwn));
        }
        m_open = true;
        const std::uint32_t met = m_session.mod.relocate(m_result) + 0x18;
        m_met_before = memory.read<std::uint32_t>(met);
        memory.write(met, std::uint32_t{0});
    }

    void after_update(int slot) override {
        if (slot != m_updating) return;
        if (m_open) {
            const openrac::Memory memory = m_session.mod.memory();
            const std::uint32_t result = m_session.mod.relocate(m_result) + 0x18, met = memory.read<std::uint32_t>(result);
            if (met == 0) memory.write(result, m_met_before);
            const std::uint32_t at = m_session.world.address(slot);
            const auto known = m_shots.find(slot);
            // One may look further ahead than it flies. It has met the shield once that is the end of it.
            const bool over = at == 0 || memory.read<std::uint8_t>(at + 0x20) >= 0x80 || known == m_shots.end() ||
                              m_session.world.identity(at) != known->second.identity || memory.read<std::uint8_t>(at + 0x20) != known->second.state;
            for (const Wall& w : m_walls) {
                const std::uint32_t wall = address(w);
                if (wall == 0) continue;
                if (memory.read<std::uint8_t>(wall + kHitSlot) != 0xFF || (met == wall && over)) struck(w);
                // Whoever looks later finds a moby without a collision there, as after any that is gone.
                if (met == wall) memory.write(result, std::uint32_t{0});
            }
            // Without mobys of its own the shields end what flies through them.
            if (at != 0 && !over) stop_it(slot, at);
        }
        close();
        m_updating = -1;
    }

    bool hit(std::uint32_t victim, std::uint32_t request) override {
        for (const Wall& w : m_walls) {
            if (address(w) != victim || victim == 0) continue;
            if (m_open) struck(w);
            return true;
        }
        // An enemy that hurts the hero from further off without a shot: as RAC3's, its aim ends at the shield.
        if (victim != m_session.hero.body() || m_updating < 0 || !m_creature || !GameWorld::in_memory(request)) return false;
        const Vec hero = m_session.hero.position() + Vec{0.0f, 0.0f, 1.0f}, from = m_from + Vec{0.0f, 0.0f, 1.0f};
        if (length(hero - from) < kArm) return false;
        for (const Wall& w : m_walls) {
            if (!w.side.crossed(from, hero)) continue;
            struck(w);
            return true;
        }
        return false;
    }

private:
    static constexpr std::uint32_t kState = 0x20, kScale = 0x2C, kFlags = 0x34, kOwn = 0x68, kCollision = 0x98, kHitSlot = 0xA8;  // in a moby
    static constexpr float kArm = 4.0f;      // units: closer than that an enemy strikes past it
    static constexpr float kMoves = 0.12f;   // units a tick: what is slower is no shot
    static constexpr float kAtHand = 3.0f;   // units: what appears this close to the hero is his own
    static constexpr int kNew = 3;           // ticks

    struct Wall {
        Side side;
        int slot = -1;
        std::uint32_t identity = 0;
        bool here = true;
    };
    struct Shot {
        std::uint32_t identity = 0;
        Vec at;
        float speed = 0.0f;
        int age = 0;
        std::uint8_t state = 0;
        bool his = false, seen = true;
    };

    // The mesh in the game's own form: an eight-sided plate as wide as RAC3's twelve-sided one, seen from both sides.
    struct Mesh {
        std::uint16_t bones[2] = {0, 0};
        std::int32_t round = 0, triangle_bytes = sizeof triangles, point_bytes = sizeof points;
        std::int16_t points[8][4] = {};
        std::uint8_t triangles[12][4] = {};
    };
    static constexpr float kPlate = 23600.0f;  // of 1024 to a unit, before its scale
    static Mesh mesh() {
        static_assert(sizeof(Mesh) == 128);  // as much as every moby the game makes has of its own
        constexpr std::uint8_t kMaterial = 127;  // RAC3's
        Mesh m;
        for (std::size_t i = 0; i < 8; ++i) {
            const float a = (static_cast<float>(i) + 0.5f) * 3.1415927f / 4.0f;
            m.points[i][1] = static_cast<std::int16_t>(std::cos(a) * kPlate);
            m.points[i][2] = static_cast<std::int16_t>(std::sin(a) * kPlate);
        }
        for (std::uint8_t i = 0; i < 6; ++i) {
            const auto b = static_cast<std::uint8_t>(i + 1), c = static_cast<std::uint8_t>(i + 2);
            const std::uint8_t front[4] = {0, b, c, kMaterial}, back[4] = {0, c, b, kMaterial};
            std::memcpy(m.triangles[i], front, 4), std::memcpy(m.triangles[i + 6], back, 4);
        }
        return m;
    }

    std::uint32_t address(const Wall& w) const {
        const std::uint32_t at = w.slot >= 0 ? m_session.world.address(w.slot) : 0;
        return at != 0 && m_session.world.identity(at) == w.identity ? at : 0;
    }

    Wall made(const Shield& s) {
        Wall w;
        openrac_moby pose{};
        pose.size = sizeof pose;
        pose.position[0] = s.at.x, pose.position[1] = s.at.y, pose.position[2] = s.at.z;
        pose.anim_speed = 1.0f;
        // Any class this level has: the crates, then what the game's own guns shoot.
        for (const int kind : {500, 501, 511, 505, 121, 1498}) {
            const int slot = m_session.mod.moby_spawn(kind, pose);
            const std::uint32_t at = slot >= 0 ? m_session.world.address(slot) : 0;
            if (at == 0) continue;
            if (!GameWorld::in_memory(m_session.mod.memory().read<std::uint32_t>(at + kOwn))) {
                m_session.mod.moby_kill(slot);
                continue;
            }
            m_session.mod.moby_hide(slot, true);
            w.slot = slot, w.identity = m_session.world.identity(at);
            return w;
        }
        if (!m_told) m_told = true, m_session.mod.info("Holo Shield Glove: this level has nothing to make a shield's collision of, so shields take out the shots that cross them");
        return w;
    }

    // Held still, seen by nobody, and with no collision but while a shot is updated.
    void place(const Wall& w, const Shield& s) const {
        const std::uint32_t at = address(w);
        if (at == 0) return;
        const openrac::Memory memory = m_session.mod.memory();
        const auto own = memory.read<std::uint32_t>(at + kOwn);
        memory.write(own, mesh());
        // Hidden, without an update, bounds or movements of its own, with the axes it is given, and to be hit; no health
        // and no target.
        constexpr std::uint16_t kSet = 0x1 | 0x2 | 0x4 | 0x40 | 0x100 | 0x4000, kClear = 0x20 | 0x1000 | 0x8000;
        memory.write(at + kFlags, static_cast<std::uint16_t>((memory.read<std::uint16_t>(at + kFlags) & ~kClear) | kSet));
        const auto axis = [&](std::uint32_t row, Vec v) {
            const float four[4] = {v.x, v.y, v.z, 0.0f};
            memory.write(at + row, four);
        };
        axis(0xC0, s.x), axis(0xD0, s.y * s.width), axis(0xE0, s.z * s.height);
        memory.write(at + 0x9C, std::int32_t{0});
        // Its bounding sphere, which the game otherwise takes from its class's movement.
        const std::uint8_t frame = memory.read<std::uint8_t>(at + 0x42);
        memory.write(at + 0x43, frame), memory.write(at + 0x61, frame);
        const float bounds[4] = {0.0f, 0.0f, 0.0f, kPlate * std::max(s.width, s.height)};
        memory.write(at + 0x80, bounds);
        memory.write(at + kHitSlot, std::uint8_t{0xFF});
        // The game gives it its place among the mobys a line can meet only while it has a collision.
        memory.write(at + kCollision, own);
        m_session.world.put(at, {s.at, m_session.world.vec(at + 0xF0), kModelScale});
        memory.write(at + kCollision, std::uint32_t{0});
    }

    void close() {
        if (!m_open) return;
        m_open = false;
        const openrac::Memory memory = m_session.mod.memory();
        for (const Wall& w : m_walls) {
            const std::uint32_t at = address(w);
            if (at == 0) continue;
            memory.write(at + kCollision, std::uint32_t{0});
            memory.write(at + kHitSlot, std::uint8_t{0xFF});
        }
    }

    void struck(const Wall& w) {
        if (std::find(m_hits.begin(), m_hits.end(), w.side.id) == m_hits.end()) m_hits.push_back(w.side.id);
    }

    // What could be a shot: nothing that lives, breaks or is picked up, and none of the hero's things.
    bool could_be(int slot, std::uint32_t at) const {
        const auto kind = m_session.mod.memory().read<std::uint16_t>(at + 0xAA);
        if (at == m_session.hero.body() || at == m_session.hero.held_gun() || (kind >= 0x0D && kind <= 0x13)) return false;
        if (m_session.world.is_enemy(at) || m_session.world.is_breakable(at)) return false;
        return std::none_of(m_walls.begin(), m_walls.end(), [&](const Wall& w) { return w.slot == slot; });
    }

    // Whose it is shows where it appears: RAC2's shots do not all say.
    bool hero_made(Vec at) const {
        const float his = length(at - m_session.hero.position());
        return his < kAtHand && std::none_of(m_enemies.begin(), m_enemies.end(), [&](Vec e) { return length(at - e) < his; });
    }

    // Each tick: what has moved how far.
    void look() {
        m_enemies.clear();
        const bool first = m_shots.empty();
        for (auto& [slot, s] : m_shots) s.seen = false;
        const openrac::Memory memory = m_session.mod.memory();
        std::vector<std::pair<int, std::uint32_t>> others;
        for (const openrac_moby& m : m_session.mod.moby_list()) {
            if (m.slot < 0 || (m.flags & OPENRAC_MOBY_DEAD) != 0 || m.state >= 0x80) continue;
            const std::uint32_t at = m_session.world.address(m.slot);
            if (at == 0) continue;
            if (m_session.world.is_enemy(at)) {
                m_enemies.push_back(m_session.world.vec(at + 0x10));
            } else if (could_be(m.slot, at)) {
                others.emplace_back(m.slot, at);
            }
        }
        for (const auto& [slot, at] : others) {
            const Vec now = m_session.world.vec(at + 0x10);
            Shot& s = m_shots[slot];
            if (const std::uint32_t identity = m_session.world.identity(at); s.identity != identity) {
                s = {};
                s.identity = identity, s.at = now;
                s.age = first ? kNew : 0;
                s.his = hero_made(now);
            } else {
                s.speed = length(now - s.at), s.at = now, ++s.age;
            }
            s.state = memory.read<std::uint8_t>(at + kState);
            s.seen = true;
        }
        for (auto s = m_shots.begin(); s != m_shots.end();) s = s->second.seen ? std::next(s) : m_shots.erase(s);
    }

    bool is_shot(int slot, std::uint32_t at) {
        const auto known = m_shots.find(slot);
        if (known != m_shots.end() && known->second.identity == m_session.world.identity(at)) {
            const Shot& s = known->second;
            return !s.his && (s.speed >= kMoves || s.age < kNew);
        }
        // Made since the last look.
        if (!could_be(slot, at)) return false;
        Shot s;
        s.identity = m_session.world.identity(at), s.at = m_from;
        s.state = m_session.mod.memory().read<std::uint8_t>(at + kState);
        s.his = hero_made(m_from);
        m_shots[slot] = s;
        return !s.his;
    }

    void stop_it(int slot, std::uint32_t at) {
        const Vec now = m_session.world.vec(at + 0x10);
        for (const Wall& w : m_walls) {
            if (address(w) != 0 || !w.side.crossed(m_from, now)) continue;
            struck(w);
            m_ended.push_back({slot, m_session.world.identity(at)});
            return;
        }
    }

    Session& m_session;
    const std::uint32_t m_result;  // g_collision_hit
    std::vector<Wall> m_walls;
    std::unordered_map<int, Shot> m_shots;  // by slot
    std::vector<Vec> m_enemies;             // where they stood at the last look
    std::vector<std::uint32_t> m_hits;
    std::vector<Target> m_ended;  // shots to take out after the game's tick
    int m_updating = -1;
    Vec m_from;  // where that one was before
    std::uint32_t m_met_before = 0;
    bool m_creature = false, m_open = false, m_told = false;
};

}  // namespace rac3::holo_shield
