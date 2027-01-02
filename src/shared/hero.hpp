// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2's hero and the gun he holds, as RAC2's own guns read them: see UpdateLockOnWeapon (the
// RYNO II) in rac2-decomp's src/levels/shared/L00_003C6298-charge-g8.c, and lancer_update in
// L00_003A6C30-g8.c.
#pragma once

#include <cstdint>
#include <cstring>
#include <string_view>

#include "shared/vec.hpp"

namespace rac3 {

// The hero record (D_00189E20) on each disc: OpenRAC's release_names.json. 0 for an unknown disc.
constexpr std::uint32_t hero_address(std::string_view disc) {
    if (disc == "ntsc" || disc == "ntsc2") return 0x00189E20;
    if (disc == "pal") return 0x00189EA0;
    return 0;
}

// What the player has (g_player_stats in rac2-decomp).
constexpr std::uint32_t player_stats_address(std::string_view disc) { return disc == "pal" ? 0x001A7A80 : 0x001A7A00; }

// The ticks a stock gun must have been out of its holster.
constexpr std::int32_t kDrawTicks = 0x17;

class Hero {
public:
    Hero(std::uint8_t* memory, std::uint32_t hero) : m_memory(memory), m_hero(hero) {}

    // False on a ledge and in the hero's other states where guns refuse to fire, and just after drawing.
    bool may_fire() const {
        return m_memory[m_hero + 0x22BC] == 0  // set by hero_set_action for each state
               && drawn() >= kDrawTicks;
    }

    // The ticks since he drew the gun he holds.
    std::int32_t drawn() const { return read<std::int32_t>(m_hero + 0x1240); }

    Vec position() const { return vec(m_hero + 0x80); }

    // Up, as his body has it.
    Vec up() const {
        const std::uint32_t own = body();
        return own != 0 ? vec(own + 0xE0) : Vec{0.0f, 0.0f, 1.0f};
    }

    // The way his body faces, and its side: unit vectors.
    Vec forward() const {
        const std::uint32_t own = body();
        return own != 0 ? unit(vec(own + 0xC0)) : aim();
    }
    Vec side() const {
        const std::uint32_t own = body();
        return own != 0 ? unit(vec(own + 0xD0)) : unit(cross(up(), aim()));
    }

    // The way he aims: a unit vector.
    Vec aim() const { return unit(vec(m_hero + 0x760)); }

    // How far he moves in a tick, or nothing while he stands: g_hero_state's velocity, as RAC2's own
    // weapon_spawn_muzzle_burst reads it.
    Vec moves() const { return read<std::int32_t>(m_hero + 0x340) != 0 ? vec(m_hero + 0x110) : Vec{}; }

    // A point `ahead` of his chest, the way he faces, and `up` above it.
    Vec ahead(float ahead, float up) const {
        const std::uint32_t own = body();
        const Vec forward = own != 0 ? vec(own + 0xC0) : vec(m_hero + 0x760);
        return vec(m_hero + 0xE0) + forward * ahead + Vec{0.0f, 0.0f, up};
    }

    // Aiming in first person (hero_set_action's 0x1D), where shots leave from the camera.
    bool in_first_person() const { return read<std::int32_t>(m_hero + 0x2294) == 0x1D; }

    // Whether the gun's own view is up by now (g_hero.item_mode in rac2-decomp): through a scope, where it has one.
    bool through_scope() const { return in_first_person() && read<std::int32_t>(m_hero + 0x1500) != 0; }

    // The states that turn the gun by themselves, where shots follow its barrel.
    bool gun_turns() const { return read<std::int16_t>(m_hero + 0x24EC) != 0; }

    // The addresses of his own moby and of the gun he holds, 0 for none.
    std::uint32_t body() const { return moby(0x2290); }
    std::uint32_t held_gun() const { return moby(0x1220); }

    // Where a shot leaves the held gun, `offset` being in the gun's own axes, and which way.
    bool muzzle(Vec offset, Vec& from, Vec& direction) const {
        const std::uint32_t gun = held_gun();
        if (gun == 0) return false;
        const Vec back = vec(gun + 0xD0);
        from = vec(gun + 0x10) + vec(gun + 0xC0) * offset.x + back * offset.y + vec(gun + 0xE0) * offset.z;
        // His aim, or along the barrel in the states that turn the gun by themselves.
        direction = gun_turns() ? back * -1.0f : vec(m_hero + 0x760);
        return true;
    }

    // Whether the pose of his last shot is still up.
    bool in_firing_pose() const { return m_memory[m_hero + 0x22B8] != 0; }

    // Keeps the firing pose up for another tick. The stock gun underneath (the Lancer) never sees the
    // fire button, so it takes the pose down once it is 10 ticks old (+0x1D8, with +0x22B8 on).
    // Below 6 the game would let some moves start that only a new shot allows.
    void hold_firing_pose() {
        const std::uint32_t age = m_hero + 0x1D8;
        if (m_memory[m_hero + 0x22B8] != 0 && read<std::int32_t>(age) > kPoseAge) {
            std::memcpy(m_memory + age, &kPoseAge, sizeof kPoseAge);
        }
    }

    // Puts his other hand on the gun as well, for guns RAC3 has him hold so. RAC2 has that pose for its own,
    // and takes it from this number (item_hands): 0 with nothing in hand, 1 or 2 as the gun's row says when it is
    // drawn, which for a borrowed look is the Lancer's 1. Drawing any gun sets it again.
    void hold_in_both_hands() {
        std::uint8_t& hands = m_memory[m_hero + 0x22BB];
        if (hands == 1) hands = 2;
    }

    // Has his arm follow his body's movements alone, as with the wrench in hand, for what RAC3 has him swing.
    void hold_as_the_wrench() {
        std::uint8_t& hands = m_memory[m_hero + 0x22BB];
        if (hands == 1 || hands == 2) hands = 0;
    }
    // Takes that back while the same gun is still out. Drawing another has done it already.
    void hold_as_a_gun() {
        std::uint8_t& hands = m_memory[m_hero + 0x22BB];
        const std::uint32_t gun = held_gun();
        if (hands == 0 && gun != 0 && read<std::uint16_t>(gun + 0xAA) == kLancerClass) hands = 1;
    }

    // Has him hold and use what he has drawn as he does the item whose row (struct WeaponRow in rac2-decomp) is at
    // `like`: with which joint and hands, and by which of his movements. `own` is the row of what he holds, a copy the
    // framework makes anew for each weapon it puts in his hand. Changes nothing unless he holds the Lancer, borrowed
    // for its look, and has those movements. Meant for every tick in hand, as drawing it sets the hands from the row.
    bool hold_like(std::uint32_t own, std::uint32_t like) {
        constexpr std::uint32_t kJoint = 0x10, kHands = 0x1C, kFireWhole = 0x28, kFireArms = 0x2C, kFireCrouched = 0x30, kHeldUp = 0x34;
        constexpr std::uint32_t kEnd = 0x02000000 - 0x100;
        const std::uint32_t gun = held_gun(), him = body();
        if (own == 0 || like == 0 || own >= kEnd || like >= kEnd || gun == 0 || him == 0) return false;
        if (read<std::uint16_t>(gun + 0xAA) != kLancerClass) return false;
        const std::uint32_t model = read<std::uint32_t>(him + 0x24);  // his class: +0x0C counts its movements, from +0x48
        if (model == 0 || model >= kEnd - 0x500) return false;
        const auto has = [&](std::int32_t movement) {
            return movement >= 0 && movement < m_memory[model + 0x0C] && read<std::uint32_t>(model + 0x48 + 4 * static_cast<std::uint32_t>(movement)) != 0;
        };
        const auto hands = read<std::int32_t>(like + kHands);
        if (hands < 0 || hands > 2 || !has(read<std::int32_t>(like + kFireWhole))) return false;
        for (const std::uint32_t arms : {kFireArms, kFireCrouched}) {
            const auto movement = read<std::int32_t>(like + arms);
            if (movement != -1 && !has(movement)) return false;
        }
        for (const std::uint32_t field : {kJoint, kHands, kFireWhole, kFireArms, kFireCrouched, kHeldUp}) {
            std::memcpy(m_memory + own + field, m_memory + like + field, sizeof(std::int32_t));
        }
        if (m_memory[m_hero + 0x22BB] <= 2) m_memory[m_hero + 0x22BB] = static_cast<std::uint8_t>(hands);
        return true;
    }

    // His health, and the most he can have: g_hero.health.hp and the first word of g_player_stats, at `stats`.
    std::int32_t health() const { return read<std::int32_t>(m_hero + 0x24CC); }
    std::int32_t most_health(std::uint32_t stats) const {
        const auto most = read<std::int32_t>(stats);
        return most > 0 && most <= 200 ? most : 0;  // never more than 80 in RAC2
    }
    // One more, as his own nanotech gives it (nanotech_ball_update). False when he has all, or none left.
    bool heal(std::uint32_t stats) {
        const std::int32_t now = health(), then = now + 1;
        if (now <= 0 || then > most_health(stats)) return false;
        std::memcpy(m_memory + m_hero + 0x24CC, &then, sizeof then);
        return true;
    }

    // Where his record (struct Hero in rac2-decomp) is.
    std::uint32_t record() const { return m_hero; }

    // Stops a held Lancer, borrowed for its look, from picking and marking a target of its own, for
    // another tick. lancer_update looks for one only while the short at +6 of its state, which it
    // counts down, is 0, and marks the one at +0.
    void hold_lancer_targeting() {
        const std::uint32_t gun = held_gun();
        if (gun == 0 || read<std::uint16_t>(gun + 0xAA) != kLancerClass) return;
        const std::uint32_t state = read<std::uint32_t>(gun + 0x68);
        if (state == 0 || state >= 0x02000000 - 0x100) return;
        constexpr std::uint32_t kNone = 0;
        constexpr std::int16_t kWait = 5;
        std::memcpy(m_memory + state, &kNone, sizeof kNone);
        std::memcpy(m_memory + state + 6, &kWait, sizeof kWait);
    }

private:
    static constexpr std::uint16_t kLancerClass = 0x5D2;
    static constexpr std::int32_t kPoseAge = 8;  // the game adds 1 before the gun looks

    template <class T>
    T read(std::uint32_t at) const {
        T value;
        std::memcpy(&value, m_memory + at, sizeof value);
        return value;
    }
    Vec vec(std::uint32_t at) const { return {read<float>(at), read<float>(at + 4), read<float>(at + 8)}; }

    std::uint32_t moby(std::uint32_t field) const {
        const std::uint32_t at = read<std::uint32_t>(m_hero + field);
        return at < 0x02000000 - 0x100 ? at : 0;  // the console's 32 MB
    }

    std::uint8_t* m_memory;
    std::uint32_t m_hero;
};

}  // namespace rac3
