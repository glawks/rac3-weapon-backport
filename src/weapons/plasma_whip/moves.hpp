// SPDX-License-Identifier: GPL-3.0-or-later
// Reads what the hero is doing, and has him strike as with the wrench: hero_set_move_state in rac2-decomp, which each
// level's program has its own copy of.
#pragma once

#include <cstdint>
#include <string>

#include "openrac/mod.hpp"

#include "shared/game_function.hpp"
#include "shared/hero.hpp"
#include "weapons/plasma_whip/stance.hpp"

namespace rac3::plasma_whip {

class Moves {
public:
    Moves(const openrac::Mod& mod, const Hero& hero) : m_mod(mod), m_hero(hero.record()) {}

    Stance stance(bool looking, bool throw_button) const {
        Stance s;
        s.state = read<std::int32_t>(0x2294), s.mode = read<std::int32_t>(0x229C);
        s.timer = read<std::int32_t>(0x1B8);
        const auto strike = read<std::int16_t>(0xBFC);  // attack_record
        s.swing = strike >= 0 && strike <= 2 ? strike : 0;
        s.frame = read<float>(0xC38);
        s.changing = read<std::int32_t>(0xC2C) != 0;
        s.landed = read<std::uint8_t>(0x49C) != 0;
        s.falling = read<std::uint8_t>(0x49E) != 0;
        s.above_ground = read<float>(0x31C);
        s.high_jump_way = read<std::int32_t>(0x4D4);
        s.rail_near = read<std::int32_t>(0x6EC) != 0;
        s.slipping = read<std::uint8_t>(0x149A) != 0;
        s.looking = looking;
        // items[0].state is 2 while what he holds is ready.
        s.locked = read<std::uint8_t>(0x22BC) != 0;
        s.hands_full = s.locked || read<std::int32_t>(0x1244) != 2;
        s.looks_through = read<std::int32_t>(0x1500) != 0;
        s.throw_button = throw_button;
        return s;
    }

    // False where this OpenRAC or this level has no such function.
    bool strike(State how) {
        const int level = m_mod.loaded_level();
        if (level != m_level) m_level = level, m_set_state = find(level);
        if (m_set_state == nullptr) return false;
        m_set_state(how, 1);
        return true;
    }

    // RAC3 has the swings of the whip go a tenth faster than the wrench's.
    void hurry() const { m_mod.memory().write(m_hero + 0xC20, 1.1f); }

private:
    using SetState = void (*)(int state, int animate);

    template <class T>
    T read(std::uint32_t offset) const {
        return m_mod.memory().read<T>(m_hero + offset);
    }

    // Each disc's names, from OpenRAC's release_names.json. Levels with one address share a copy.
    SetState find(int level) const {
        struct Copy {
            std::uint32_t levels;  // a bit for each
            const char *ntsc, *ntsc2, *pal;
        };
        const auto on = [](auto... levels) { return ((1u << levels) | ...); };
        const Copy copies[] = {
            {on(0, 2, 5, 6, 10, 14, 15, 24, 25, 26, 30), "func_L00_002C42E0", "func_L00_002C4560", "L00_002C4480"},
            {on(1), "func_L01_002BEB90", "func_L01_002BEEA8", "L01_002BEC60"},
            {on(3), "func_L03_002C6F08", "func_L03_002C7288", "L03_002C7068"},
            {on(4), "func_L04_002E7C08", "func_L04_002E7F28", "L04_002E7DA8"},
            {on(7), "func_L07_002BE770", "func_L07_002BE988", "L07_002BE8C8"},
            {on(8), "func_L08_002D2ED8", "func_L08_002D31F8", "L08_002D3078"},
            {on(9), "func_L09_002C3580", "func_L09_002C3818", "L09_002C3708"},
            {on(11), "func_L11_002D8EF8", "func_L11_002D9208", "L11_002D9038"},
            {on(12), "func_L12_002C8BD0", "func_L12_002C8DD8", "L12_002C8C58"},
            {on(13, 17), "func_L13_002CEF00", "func_L13_002CF1F8", "L13_002CF0A0"},
            {on(16), "func_L16_002C0BC8", "func_L16_002C0E50", "L16_002C0CB0"},
            {on(18), "func_L18_002E0070", "func_L18_002E02E8", "L18_002E01E0"},
            {on(19), "func_L19_002C44F8", "func_L19_002C4708", "L19_002C45D0"},
            {on(20), "func_L20_002D7730", "func_L20_002D79B0", "L20_002D7920"},
            {on(22, 23), "func_L22_002C9898", "func_L22_002C9B20", "L22_002C99C8"},
        };
        for (const Copy& c : copies) {
            if (level < 0 || level > 31 || (c.levels >> level & 1) == 0) continue;
            if (const SetState found = find_function<SetState>(m_mod, c.ntsc, c.ntsc2, c.pal)) return found;
        }
        m_mod.error("Plasma Whip: no hero_set_move_state for level " + std::to_string(level) + ", so he does not swing his arm there");
        return nullptr;
    }

    const openrac::Mod& m_mod;
    std::uint32_t m_hero;
    int m_level = -2;
    SetState m_set_state = nullptr;
};

}  // namespace rac3::plasma_whip
