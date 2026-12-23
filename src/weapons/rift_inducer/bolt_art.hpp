// SPDX-License-Identifier: GPL-3.0-or-later
// Draws the bolts with RAC2's own lightning, which RAC3's comes from: the same moby class, 0x1195, the
// same two lines and the same ribbon. Its numbers are read from RAC2's level data as it runs.
// The game's own lightning always starts at the hero, so only its ribbon is used:
// wave_line_draw_ribbon, as wave_line_draw_effect calls it (rac2-decomp).
#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "openrac/mod.hpp"

#include "shared/game_function.hpp"
#include "weapons/rift_inducer/bolts.hpp"

namespace rac3::rift_inducer {

class BoltArt {
public:
    explicit BoltArt(const openrac::Mod& mod) : m_mod(mod) {
        m_ribbon = find_function<Ribbon>(mod, "func_L00_00413918", "func_L00_00414E18", "L00_00418820");
        if (m_ribbon == nullptr) mod.error("the Rift Ripper's bolts will not be seen: this OpenRAC has no wave_line_draw_ribbon");
        // g_wave_line_color and what follows it, moved as OpenRAC's data_moves.tsv has it for each disc.
        m_numbers = mod.version() == "pal" ? 0x001B1390 : mod.version() == "ntsc2" ? 0x001B1320 : 0x001B1380;
    }

    // Once a level: each has its own copy.
    void look() {
        m_shape = {};
        m_shape.noise_min = number(0x10);
        m_shape.noise_max = number(0x14);
        m_shape.bow = number(0x18);
        m_shape.bow_turn = number(0x20);
        m_shape.wave_back = number(0x28);
        m_shape.wave_step = number(0x2C);
        m_shape.swell_turn = number(0x34);
        m_shape.swell_step = number(0x38);
        m_shape.wave = number(0x3C);
        m_shape.wave_side = number(0x40);
        const int life = read<std::uint16_t>(0x5C);
        m_shape.life = pal() ? (life * 5 + 2) / 6 : life;
        m_scroll = 0.0f;
        const float sizes[] = {m_shape.noise_min, m_shape.noise_max, m_shape.bow, m_shape.wave, m_shape.wave_side};
        m_good = life > kStrikes && life < 200;
        for (const float size : sizes) m_good = m_good && std::isfinite(size) && std::fabs(size) < 10.0f;
        for (const float turn : {m_shape.bow_turn, m_shape.wave_back, m_shape.wave_step, m_shape.swell_turn, m_shape.swell_step}) {
            m_good = m_good && std::isfinite(turn) && std::fabs(turn) < 1000.0f;
        }
        if (m_good) return;
        m_mod.error("the Rift Ripper's bolts will not be seen: the game's lightning is not where this mod expects it");
        m_shape = {};
        m_shape.life = kStrikes + 1;  // they still hit
    }

    const BoltShape& shape() const { return m_shape; }

    // Queues them for the next picture.
    void draw(const std::vector<Bolt>& bolts) {
        if (!m_good || m_ribbon == nullptr || bolts.empty()) return;
        // The texture runs along all of them together. RAC3 has a place for each.
        m_scroll -= number(0x58) * (pal() ? 1.2f : 1.0f);
        if (!(m_scroll > -8.0f && m_scroll <= 0.0f)) m_scroll = 0.0f;
        const openrac::StackFrame room(m_mod, sizeof(Fake));
        const std::uint32_t at = room.address();
        for (const Bolt& b : bolts) {
            Fake f{};
            put(f.moby + 0x10, b.from);
            put(f.moby + 0xE0, {0.0f, 0.0f, 1.0f});
            put(f.moby + 0x68, at + static_cast<std::uint32_t>(offsetof(Fake, state)));
            put(f.state + 0x14, m_scroll);
            put(f.state + 0x24, kBoltColour);
            put(f.state + 0x30, b.to);
            for (std::size_t i = 0; i < b.first.size(); ++i) put(f.first + i * 16, b.first[i]);
            for (std::size_t i = 0; i < b.second.size(); ++i) put(f.second + i * 16, b.second[i]);
            m_mod.memory().write(at, f);
            const auto line = [&](std::size_t points, int count, std::uint32_t core, std::uint32_t glow) {
                m_ribbon(static_cast<int>(at), static_cast<int>(at + points), read<std::int32_t>(core), read<std::int32_t>(glow), count);
            };
            line(offsetof(Fake, first), 10, 0x44, 0x4C);
            line(offsetof(Fake, second), 20, 0x48, 0x50);
        }
    }

private:
    using Ribbon = void (*)(int moby, int points, int core_opacity, int glow_opacity, int count);
    static constexpr int kStrikes = 6;  // the tick a bolt hits on, at 60 a second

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

    bool pal() const { return m_mod.version() == "pal"; }
    template <class T>
    T read(std::uint32_t offset) const {
        return m_mod.memory().read<T>(m_mod.relocate_level(0, m_numbers + offset));
    }
    float number(std::uint32_t offset) const { return read<float>(offset); }

    const openrac::Mod& m_mod;
    Ribbon m_ribbon = nullptr;
    openrac::gaddr m_numbers = 0;
    BoltShape m_shape;
    float m_scroll = 0.0f;
    bool m_good = false;
};

}  // namespace rac3::rift_inducer
