// SPDX-License-Identifier: GPL-3.0-or-later
// How far its scope is zoomed in: flux_scope_update's part of it (PAL func_L01_00344D68 in rac3-decomp), which
// RAC2's own Pulse Rifle does the same (UpdateScopedWeapon in rac2-decomp). No engine calls here.
#pragma once

#include <algorithm>
#include <cstddef>

namespace rac3::flux_rifle {

class Scope {
public:
    static constexpr float kDegree = 0.017453292f;
    static constexpr float kWidest = 1.1243411f;    // radians across: RAC2's picture without a scope (CAM_DEFAULT_FOV)
    static constexpr float kStep = 0.01f;           // a tick, on both discs
    // V3 and later see twice as far.
    static constexpr float narrowest(std::size_t level) { return (level >= 2 ? 10.0f : 20.0f) * kDegree; }

    enum class Moves { No, In, Out };

    // One game tick. `in` and `out` are its buttons, which do something only while the rifle is `ready` to fire.
    void tick(bool scoped, bool ready, bool in, bool out, std::size_t level) {
        const float least = narrowest(level);
        m_moves = Moves::No;
        m_level = level;
        m_on = scoped;
        if (!scoped) {
            // The next look starts a quarter of the way in.
            m_across = kWidest + (least - kWidest) * 0.25f;
            return;
        }
        if (ready && in && m_across > least) {
            m_across -= kStep, m_moves = Moves::In;
        } else if (ready && !in && out && m_across < kWidest) {
            m_across += kStep, m_moves = Moves::Out;
        }
        m_across = std::clamp(m_across, least, kWidest);
    }

    bool on() const { return m_on; }
    Moves moves() const { return m_moves; }
    float across() const { return m_across; }  // radians
    // 1 with the picture as wide as without it, 0 zoomed in all the way: how fast he still turns.
    float width() const { return (m_across - narrowest(m_level)) / (kWidest - narrowest(m_level)); }

private:
    bool m_on = false;
    Moves m_moves = Moves::No;
    std::size_t m_level = 0;
    float m_across = kWidest;
};

// The red mark that blinks while an enemy is under the crosshair.
class EnemyMark {
public:
    explicit EnemyMark(bool pal) : m_pal(pal) {}

    void tick(bool enemy) {
        if (!enemy) return;  // it goes on from where it was, as RAC3's
        if (++m_ticks >= (m_pal ? 26 : 31)) m_ticks = 0;
    }
    bool shown(bool enemy) const { return enemy && m_ticks >= (m_pal ? 13 : 15); }

private:
    bool m_pal;
    int m_ticks = 0;
};

}  // namespace rac3::flux_rifle
