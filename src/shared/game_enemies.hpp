// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2's side of enemies that fade away. How one is removed is the Sheepinator's way, which takes any
// enemy out of a level without its own death (sheep_spawn_from_object, func_L00_00403730 in
// rac2-decomp): the kill is recorded (SetDeathBits), then the moby is deleted, or told to retire when
// its level uses it again (mode 1, the byte at +0xE of its target record).
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <utility>
#include <vector>

#include "openrac/mod.hpp"

#include "shared/enemy_fades.hpp"
#include "shared/game_function.hpp"
#include "shared/game_world.hpp"
#include "shared/hero.hpp"
#include "shared/pose.hpp"

namespace rac3 {

class GameEnemies final : public FadingEnemies {
public:
    GameEnemies(const openrac::Mod& mod, const Hero& hero, const GameWorld& world) : m_mod(mod), m_hero(hero), m_world(world) {
        m_record_death = find_function<RecordDeath>(mod, "func_002A6C58", "func_002A7AA8", "002A7650");   // SetDeathBits
        m_item_of = find_function<ItemOf>(mod, "func_002AD980", "func_002AE7E8", "002AE4E0");             // moby_get_kind_slot
        m_scatter = find_function<Scatter>(mod, "func_002A99A0", "func_002AA808", "002AA408");            // coll_scatter_points_in_shapes
        m_pose = find_function<PoseJoints>(mod, "func_002A3110", "func_002A3F60", "002A3B08");            // poses joints
        m_animate = find_function<Animate>(mod, "func_002A05A8", "func_002A13E0", "002A0F68");         // a moby's animation, a tick on
        if (!able()) mod.error("enemies will die their own deaths: this OpenRAC has no SetDeathBits or moby_get_kind_slot");
    }

    bool able() const { return m_record_death != nullptr && m_item_of != nullptr; }

    // The enemy a hit of `damage` on `slot` kills, when it is one that may be taken out of its level:
    // the Sheepinator's rule (sheepinator_find_target), which leaves out mode 3. RAC3 has the same.
    // For an enemy of several mobys it is the one that leads.
    Target doomed(int slot, float damage) const {
        const std::uint32_t at = leader(m_world.address(slot));
        if (!able() || !alive(at) || !m_world.is_enemy(at)) return {};
        const std::uint32_t record = m_world.target_record(at), hit = m_world.target_record(m_world.address(slot));
        if (record == 0 || hit == 0) return {};
        const auto mode = read<std::uint8_t>(record + kMode);
        const float health = read<float>(hit);
        if (mode == 2 || mode == 3 || !(health > 0.0f) || health > damage) return {};
        return {m_mod.moby_slot_of(at), m_world.identity(at)};
    }

    // The enemy `slot` is part of.
    Target whole(int slot) const {
        const std::uint32_t at = leader(m_world.address(slot));
        return at != 0 ? Target{m_mod.moby_slot_of(at), m_world.identity(at)} : Target{};
    }

    // The slots of its parts, its own first.
    std::vector<int> slots(Target enemy) const {
        std::vector<int> all;
        const std::uint32_t at = m_world.address(enemy.slot);
        if (!alive(at) || m_world.identity(at) != enemy.identity) return all;
        for (const std::uint32_t part : members(at)) all.push_back(m_mod.moby_slot_of(part));
        return all;
    }

    // Whether the Sheepinator leaves it alone: a boss or the like.
    bool immune(Target enemy) const {
        const std::uint32_t at = m_world.address(enemy.slot), record = at != 0 ? m_world.target_record(at) : 0;
        if (record == 0) return true;
        const auto mode = read<std::uint8_t>(record + kMode);
        return mode == 2 || mode == 3;
    }

    Vec place(Target enemy) const { return m_world.vec(m_world.address(enemy.slot) + 0x10); }

    // Its limbs, where they are now, as RAC3 takes them (func_003C2B88): the shapes its shadow is cast
    // from. For an enemy that casts none, places in its collision shapes.
    EnemyBody body(Target enemy) const {
        EnemyBody body;
        const std::vector<std::uint32_t> all = members(m_world.address(enemy.slot));
        for (const std::uint32_t at : all) limbs_of(at, body.limbs);
        if (body.limbs.empty()) {
            for (const std::uint32_t at : all) points_of(at, body.points);
        }
        return body;
    }

    bool hold(Target enemy) override { return take(enemy, true); }
    // As hold(), for one that is to be moved: it goes on with its animation (see put()).
    bool seize(Target enemy) { return take(enemy, false); }

    // Where the parts of a held enemy are, the leader first. None when it is not held.
    std::vector<Pose> poses(Target enemy) const {
        std::vector<Pose> all;
        if (const Held* const h = find(enemy)) {
            for (const Part& p : h->parts) all.push_back(m_world.pose(p.at));
        }
        return all;
    }
    // Moves them, a tick at a time. False once the game has taken it back.
    bool put(Target enemy, const std::vector<Pose>& poses) {
        if (!held(enemy)) return false;
        const Held& h = *find(enemy);
        for (std::size_t i = 0; i < h.parts.size() && i < poses.size(); ++i) {
            const Part& p = h.parts[i];
            if (!same(p)) continue;
            // As the game's own loop does for every moby that is not held.
            if (m_animate != nullptr && (read<std::uint16_t>(p.at + kFlags) & kNoAnimation) == 0) m_animate(static_cast<int>(p.at));
            m_world.put(p.at, poses[i]);
        }
        return true;
    }

    bool held(Target enemy) override {
        const Held* const h = find(enemy);
        if (h == nullptr) return false;
        const Part& first = h->parts.front();
        if (same(first) && (read<std::uint16_t>(first.at + kFlags) & kStill) != 0 && read<std::uint32_t>(first.at + 0x98) == 0) return true;
        // Its level took it back. What it left behind goes too.
        if (!same(first)) {
            for (std::size_t i = 1; i < h->parts.size(); ++i) remove(h->parts[i]);
        }
        forget(enemy);
        return false;
    }

    void tint(Target enemy, std::uint32_t tint, float left) override {
        const Held* const h = find(enemy);
        if (h == nullptr) return;
        for (const Part& p : h->parts) {
            if (same(p)) show(p, mixed(tint, p.colour, left), fading_opacity(left));
        }
    }

    void finish(Target enemy) override {
        const Held* const h = find(enemy);
        if (h == nullptr) return;
        const Part& first = h->parts.front();
        const std::uint32_t at = first.at, record = m_world.target_record(at);
        for (const Part& p : h->parts) {
            if (same(p)) write<std::uint8_t>(p.at + 0xA8, 0xFF);  // the hit that waits for it, never to be read
        }
        if (record != 0) write<std::uint8_t>(record + kItem, h->item);
        m_record_death(at, 0, 3);
        if (record != 0 && read<std::uint8_t>(record + kMode) == 1) {
            // Some of these record their death once more as they retire: it must not count again.
            write<std::uint32_t>(at + 0xB4, 0);  // its bolts and its XP
            write<std::uint8_t>(at + kRewards, read<std::uint8_t>(at + kRewards) | kNoRewards);
            for (const Part& p : h->parts) {
                if (!same(p)) continue;
                if (h->moves) m_world.put(p.at, p.before);
                for (std::size_t i = 0; i < kStopped.size(); ++i) write(p.at + kStopped[i], p.stopped[i]);
                write<std::uint16_t>(p.at + kFlags, (read<std::uint16_t>(p.at + kFlags) & ~kStill) | p.still);
            }
            write<std::uint8_t>(record + kMode, 2);
            return;
        }
        for (const Part& p : h->parts) remove(p);
        forget(enemy);
    }

    void settle(Target enemy) override {
        const Held* const h = find(enemy);
        if (h == nullptr) return;
        for (const Part& p : h->parts) {
            if (!same(p)) continue;
            show(p, p.colour, p.opacity);
            write<std::uint8_t>(p.at + kRewards, p.rewards);
        }
        forget(enemy);
    }

    void clear() { m_held.clear(); }

private:
    // Pointers are addresses in the game's memory.
    using RecordDeath = void (*)(std::uint32_t moby, std::int32_t flags, std::int32_t arg);
    using ItemOf = std::int32_t (*)(int moby);
    using PoseJoints = void (*)(int moby, int count, int output);
    using Animate = void (*)(int moby);
    using Scatter = int (*)(float density, int moby, int limit, int output, int mask);

    static constexpr std::uint32_t kOpacity = 0x23, kFlags = 0x34, kColour = 0x3C, kRewards = 0xB1;  // in a moby
    static constexpr std::uint32_t kMode = 0x0E, kItem = 0x17;                                       // in a target record
    static constexpr std::array<std::uint32_t, 3> kStopped = {0x44, 0x48, 0x98};  // its animation and its collision
    static constexpr std::uint16_t kStill = 2, kNoAnimation = 0x40;
    static constexpr std::uint32_t kCollision = 0x98;
    static constexpr std::uint8_t kNoRewards = 0x80;
    // A Megacorp Trooper is its legs, which lead, a torso and two arms: trooper_legs_init
    // (L09_003F7CE0-g8.c) in rac2-decomp.
    static constexpr std::uint16_t kLegs = 0xD0F, kTorso = 0xD0E, kArm = 0xD66;

    struct Part {
        std::uint32_t at = 0, identity = 0, colour = 0;
        std::uint16_t still = 0;  // some parts of an enemy always are
        std::uint8_t opacity = 0, rewards = 0;
        std::array<std::uint32_t, 3> stopped{};
        Pose before;
    };
    struct Held {
        Target enemy;
        std::uint8_t item = 0xFF;
        bool moves = false;
        std::vector<Part> parts;  // the leader first
    };

    static constexpr std::uint32_t kScratch = 0x70000000, kScratchSize = 0x4000;
    static constexpr int kMostJoints = 0x7F;
    static constexpr float kLargest = 40.0f;
    // One of a shadow block's shapes, in the class's units.
    struct Record {
        int first = 0, second = 0;  // joints
        Vec from, to;
        float radius = 0.0f;
        bool ball = true;
    };

    template <class T>
    T read(std::uint32_t at) const {
        return m_mod.memory().read<T>(at);
    }
    template <class T>
    void write(std::uint32_t at, T value) const {
        m_mod.memory().write(at, value);
    }

    bool alive(std::uint32_t at) const { return at != 0 && m_mod.moby_slot_of(at) >= 0 && read<std::uint8_t>(at + 0x20) < 0x80; }
    bool same(const Part& p) const { return alive(p.at) && m_world.identity(p.at) == p.identity; }

    // The moby a trooper's part points to, when it is what it should be.
    std::uint32_t linked(std::uint32_t at, std::uint32_t field, std::uint16_t type) const {
        const auto own = read<std::uint32_t>(at + 0x68);
        if (!GameWorld::in_memory(own)) return 0;
        const auto other = read<std::uint32_t>(own + field);
        return GameWorld::in_memory(other) && alive(other) && read<std::uint16_t>(other + 0xAA) == type ? other : 0;
    }
    std::uint32_t leader(std::uint32_t at) const {
        if (!alive(at) || read<std::uint16_t>(at + 0xAA) != kTorso) return at;
        const std::uint32_t legs = linked(at, 0x70, kLegs);
        return legs != 0 ? legs : at;
    }
    std::vector<std::uint32_t> members(std::uint32_t at) const {
        std::vector<std::uint32_t> all = {at};
        if (read<std::uint16_t>(at + 0xAA) != kLegs) return all;
        for (const std::uint32_t part : {linked(at, 0x2F8, kTorso), linked(at, 0x2F0, kArm), linked(at, 0x2F4, kArm)}) {
            if (part != 0) all.push_back(part);
        }
        return all;
    }

    // A class's shadow block lies just before its skeleton, as long in 16 bytes as its byte +0xF says: a
    // record a shape, the last one marked. RAC1 and RAC3 have the same.
    void limbs_of(std::uint32_t at, std::vector<Limb>& all) const {
        const auto type = read<std::uint32_t>(at + 0x24);
        if (m_pose == nullptr || !GameWorld::in_memory(type)) return;
        const std::uint32_t size = read<std::uint8_t>(type + 0xF) * 16u, end = read<std::uint32_t>(type + 0x14);
        if (size == 0 || !GameWorld::in_memory(end) || !GameWorld::in_memory(end - size)) return;
        const int joints = std::min<int>(read<std::uint8_t>(type + 8), kMostJoints);
        std::vector<Record> records;
        int posed = 0;
        for (std::uint32_t record = end - size;;) {
            if (record + 0x20 > end) return;
            const auto kind = read<std::uint8_t>(record);
            const std::uint32_t length = kind == 0 ? 0x20 : 0x30;
            if (kind > 1 || read<std::uint16_t>(record + 2) != length || record + length > end) return;
            Record r;
            r.first = kind == 0 ? read<std::int32_t>(record + 4) : read<std::uint16_t>(record + 4);
            r.second = kind == 0 ? r.first : read<std::uint16_t>(record + 6);
            if (r.first < 0 || r.first >= joints || r.second >= joints) return;
            r.from = m_world.vec(record + 0x10);
            r.radius = read<float>(record + 0x1C);
            if (kind == 1) {
                r.to = m_world.vec(record + 0x20);
                // One whose far end has no radius counts as a ball in RAC3.
                r.ball = read<float>(record + 0x2C) == 0.0f;
            }
            records.push_back(r);
            posed = std::max({posed, r.first + 1, r.second + 1});
            if (read<std::uint8_t>(record + 1) != 0) break;
            record += length;
        }

        // Asked for matrices alone, the game leaves joint n's in its scratchpad at n * 0x40: three axes,
        // then its place, in the class's own units. What was there is put back.
        const auto kept = read<std::array<std::uint8_t, kScratchSize>>(kScratch);
        m_pose(static_cast<int>(at), posed, static_cast<int>(0x80000000u));
        const float scale = read<float>(at + 0x2C) / 1024.0f;
        const Vec place = m_world.vec(at + 0x10);
        const auto on_joint = [&](int joint, Vec v) {
            const Vec p = turned_by(kScratch + static_cast<std::uint32_t>(joint) * 0x40, v) +
                          m_world.vec(kScratch + static_cast<std::uint32_t>(joint) * 0x40 + 0x30);
            return place + turned_by(at + 0xC0, p * scale);
        };
        std::vector<Limb> found;
        bool good = true;
        for (const Record& r : records) {
            Limb limb;
            limb.from = on_joint(r.first, r.from);
            limb.ball = r.ball;
            if (!limb.ball) limb.to = on_joint(r.second, r.to);
            limb.radius = r.radius * scale;
            // No enemy is that large, so this is not what it was taken for. Also false for no number.
            good = good && limb.radius >= 0.0f && limb.radius < kLargest && length(limb.from - place) < kLargest &&
                   (limb.ball || length(limb.to - place) < kLargest);
            if (limb.radius > 0.0f) found.push_back(limb);
        }
        write(kScratch, kept);
        if (good) all.insert(all.end(), found.begin(), found.end());
    }
    // `v` by the three rows at `axes`.
    Vec turned_by(std::uint32_t axes, Vec v) const {
        return m_world.vec(axes) * v.x + m_world.vec(axes + 0x10) * v.y + m_world.vec(axes + 0x20) * v.z;
    }

    // The game's own choice of places, spread evenly.
    void points_of(std::uint32_t at, std::vector<Vec>& all) const {
        constexpr int kPoints = 64;
        const auto type = read<std::uint32_t>(at + 0x24);
        if (m_scatter == nullptr || !GameWorld::in_memory(type)) return;
        const auto list = read<std::uint32_t>(type + 0x10);
        if (!GameWorld::in_memory(list) || read<std::int32_t>(list + 4) <= 0) return;
        const openrac::StackFrame room(m_mod, kPoints * 16);
        const int count = m_scatter(1.0e6f, static_cast<int>(at), kPoints, static_cast<int>(room.address()), 0xFFFF);
        for (int n = 0; n < std::min(count, kPoints); ++n) {
            all.push_back(m_world.vec(room.address() + static_cast<std::uint32_t>(n) * 16));
        }
    }

    void show(const Part& p, std::uint32_t colour, int opacity) const {
        for (std::uint32_t i = 0; i < 3; ++i) write(p.at + kColour + i, static_cast<std::uint8_t>(colour >> (8 * i)));
        write(p.at + kOpacity, static_cast<std::uint8_t>(opacity));
    }
    void remove(const Part& p) const {
        if (same(p)) m_mod.moby_kill(m_mod.moby_slot_of(p.at));
    }

    bool take(Target enemy, bool stop) {
        const std::uint32_t at = m_world.address(enemy.slot), gun = m_hero.held_gun() != 0 ? m_hero.held_gun() : m_hero.body();
        if (!able() || !alive(at) || m_world.identity(at) != enemy.identity || gun == 0) return false;
        Held held;
        held.enemy = enemy;
        held.moves = !stop;
        held.item = static_cast<std::uint8_t>(m_item_of(static_cast<int>(gun)));
        for (const std::uint32_t part : members(at)) {
            Part p;
            p.at = part;
            p.identity = m_world.identity(part);
            p.colour = read<std::uint32_t>(part + kColour) & 0xFFFFFF;
            p.opacity = read<std::uint8_t>(part + kOpacity);
            p.still = read<std::uint16_t>(part + kFlags) & kStill;
            p.rewards = read<std::uint8_t>(part + kRewards);
            p.before = m_world.pose(part);
            for (std::size_t i = 0; i < kStopped.size(); ++i) p.stopped[i] = read<std::uint32_t>(part + kStopped[i]);
            held.parts.push_back(p);
            // As func_L01_00315900 does.
            write<std::uint16_t>(part + kFlags, read<std::uint16_t>(part + kFlags) | kStill);
            for (const std::uint32_t field : kStopped) {
                if (stop || field == kCollision) write<std::uint32_t>(part + field, 0);
            }
            // Dead to whatever looks for a target.
            if (const std::uint32_t record = m_world.target_record(part)) write(record, 0.0f);
        }
        forget(enemy);
        m_held.push_back(std::move(held));
        return true;
    }

    const Held* find(Target enemy) const {
        for (const Held& h : m_held) {
            if (h.enemy.slot == enemy.slot && h.enemy.identity == enemy.identity) return &h;
        }
        return nullptr;
    }
    void forget(Target enemy) {
        m_held.erase(std::remove_if(m_held.begin(), m_held.end(),
                                    [&](const Held& h) { return h.enemy.slot == enemy.slot; }),
                     m_held.end());
    }

    const openrac::Mod& m_mod;
    const Hero& m_hero;
    const GameWorld& m_world;
    RecordDeath m_record_death = nullptr;
    ItemOf m_item_of = nullptr;
    Scatter m_scatter = nullptr;
    PoseJoints m_pose = nullptr;
    Animate m_animate = nullptr;
    std::vector<Held> m_held;
};

}  // namespace rac3
