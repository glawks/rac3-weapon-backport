// SPDX-License-Identifier: GPL-3.0-or-later
// Draws RAC3's lightning with RAC2's own. RAC3's was made from it: the same moby class, 0x1195, the
// same two lines and the same ribbon. The game's own always starts at the hero, so only its ribbon is
// used: wave_line_draw_ribbon, as wave_line_draw_effect calls it (rac2-decomp). It takes its widths and
// the colour of its core from RAC2's level data, which has RAC3's for the length of a call.
#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "openrac/mod.hpp"

#include "shared/game_function.hpp"
#include "shared/lightning.hpp"

namespace rac3 {

class LightningArt {
public:
    // `bolts` is what it says in the log when they cannot be seen, such as "the Rift Ripper's bolts".
    LightningArt(const openrac::Mod& mod, std::string bolts) : m_mod(mod), m_name(std::move(bolts)) {
        m_ribbon = find_function<Ribbon>(mod, "func_L00_00413918", "func_L00_00414E18", "L00_00418820");
        if (m_ribbon == nullptr) mod.error(m_name + " will not be seen: this OpenRAC has no wave_line_draw_ribbon");
        // g_wave_line_color and what follows it, moved as OpenRAC's data_moves.tsv has it for each disc.
        m_numbers = mod.version() == "pal" ? 0x001B1390 : mod.version() == "ntsc2" ? 0x001B1320 : 0x001B1380;
    }

    // Once a level: each has its own copy of the numbers.
    void look() {
        m_scroll = 0.0f;
        // They are what they are taken for when each could be one.
        m_good = true;
        for (const std::uint32_t at : {kWidthEnd, kWidth, kGlowWidth, kNoise, kScrolls}) {
            const float size = read<float>(at);
            m_good = m_good && std::isfinite(size) && size >= 0.0f && size < 100.0f;
        }
        for (const std::uint32_t at : {kFirstCore, kSecondCore, kFirstGlow, kSecondGlow}) m_good = m_good && read<std::uint32_t>(at) <= 0xFF;
        const int life = read<std::uint16_t>(kLife);
        m_good = m_good && life > 0 && life < 200;
        if (!m_good) m_mod.error(m_name + " will not be seen: the game's lightning is not where this mod expects it");
    }

    // The texture runs along all of them together. RAC3 has a place for each.
    void tick(bool any) {
        if (any) m_scroll -= m_mod.version() == "pal" ? 0.24f : 0.2f;  // NTSC-U 0x1DD488
        if (!(m_scroll > -8.0f && m_scroll <= 0.0f)) m_scroll = 0.0f;
    }

    // Only while the game draws its effects.
    template <class Bolt>
    void draw(const std::vector<Bolt>& bolts) {
        if (!m_good || m_ribbon == nullptr || bolts.empty()) return;
        const openrac::Memory memory = m_mod.memory();
        const std::uint32_t numbers = place(0);
        const auto were = memory.read<Numbers>(numbers);
        Numbers ours = were;
        const auto set = [&](std::uint32_t at, auto value) { std::memcpy(ours.bytes + at, &value, sizeof value); };
        // NTSC-U 0x1DD440 to 0x1DD44C, and 0x1DD484, by which the ribbon knows a line whose ends fade.
        set(kCoreColour, std::uint32_t{0x7F7F7F7F});
        set(kWidthEnd, 0.025f), set(kWidth, 0.025f), set(kGlowWidth, 10.0f);
        set(kSecondGlow, std::int32_t{kGlow});
        memory.write(numbers, ours);
        const openrac::StackFrame room(m_mod, sizeof(Fake));
        const std::uint32_t at = room.address();
        for (const Lightning& b : bolts) {
            Fake f{};
            put(f.moby + 0x10, b.from);
            put(f.moby + 0xE0, {0.0f, 0.0f, 1.0f});
            put(f.moby + 0x68, at + static_cast<std::uint32_t>(offsetof(Fake, state)));
            put(f.state + 0x14, m_scroll);
            put(f.state + 0x24, b.colour);
            put(f.state + 0x30, b.to);
            for (std::size_t i = 0; i < b.first.size(); ++i) put(f.first + i * 16, b.first[i]);
            for (std::size_t i = 0; i < b.second.size(); ++i) put(f.second + i * 16, b.second[i]);
            m_mod.memory().write(at, f);
            const auto line = [&](std::size_t points, int count) {
                m_ribbon(static_cast<int>(at), static_cast<int>(at + points), kCore, kGlow, count);
            };
            line(offsetof(Fake, first), 10);
            line(offsetof(Fake, second), 20);
        }
        memory.write(numbers, were);
    }

private:
    using Ribbon = void (*)(int moby, int points, int core_opacity, int glow_opacity, int count);
    // Opacities, NTSC-U 0x1DD478 to 0x1DD484: the same for both lines.
    static constexpr int kCore = 128, kGlow = 64;
    // Where each of RAC2's numbers is, from g_wave_line_color on.
    static constexpr std::uint32_t kCoreColour = 0x00, kWidthEnd = 0x04, kWidth = 0x08, kGlowWidth = 0x0C, kNoise = 0x14,
                                   kFirstCore = 0x44, kSecondCore = 0x48, kFirstGlow = 0x4C, kSecondGlow = 0x50, kScrolls = 0x58, kLife = 0x5C;
    struct Numbers {
        std::uint8_t bytes[kSecondGlow + 4];
    };

    // As much of a lightning moby as the ribbon looks at, then its lines.
    struct Fake {
        std::uint8_t moby[0x100];
        std::uint8_t state[0x80];
        std::uint8_t first[10 * 16];
        std::uint8_t second[20 * 16];
    };

    template <class T>
    static void put(std::uint8_t* to, T value) {
        std::memcpy(to, &value, sizeof value);
    }
    static void put(std::uint8_t* to, Vec v) {
        const float four[4] = {v.x, v.y, v.z, 1.0f};
        std::memcpy(to, four, sizeof four);
    }

    std::uint32_t place(std::uint32_t offset) const { return m_mod.relocate_level(0, m_numbers + offset); }
    template <class T>
    T read(std::uint32_t offset) const {
        return m_mod.memory().read<T>(place(offset));
    }

    const openrac::Mod& m_mod;
    std::string m_name;
    Ribbon m_ribbon = nullptr;
    openrac::gaddr m_numbers = 0;
    float m_scroll = 0.0f;
    bool m_good = false;
};

}  // namespace rac3
