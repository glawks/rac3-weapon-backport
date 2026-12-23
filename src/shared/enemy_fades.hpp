// SPDX-License-Identifier: GPL-3.0-or-later
// Enemies that fade away instead of dying their own death, as RAC3's func_L01_00315900 and
// func_L01_00314158 have them: held still, tinted and gone in a second, then handed back to the
// game as killed. No engine calls here: the game answers through FadingEnemies.
#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/vec.hpp"
#include "shared/world.hpp"

namespace rac3 {

// One of the balls and capsules that follow an enemy's joints: those its shadow is cast from.
struct Limb {
    Vec from, to;
    float radius = 0.0f;  // at `from`
    bool ball = true;     // then `to` counts for nothing
};
struct EnemyBody {
    std::vector<Limb> limbs;
    std::vector<Vec> points;  // for one without limbs: places in it, or none
};

class FadingEnemies {
public:
    virtual ~FadingEnemies() = default;
    // Stops it where it is, and takes it out of the fight. False when that cannot be done.
    virtual bool hold(Target enemy) = 0;
    // False once the game has taken it back: gone, or set up anew.
    virtual bool held(Target enemy) = 0;
    // `left` of its own colour and 1 - `left` of `tint`; its opacity goes with it.
    virtual void tint(Target enemy, std::uint32_t tint, float left) = 0;
    // The kill, its rewards, and the end of it. It stays unseen.
    virtual void finish(Target enemy) = 0;
    // Some ticks later: one the game kept for another use looks as it did.
    virtual void settle(Target enemy) = 0;
};

// The colour RAC3 shows when `left` (1 to 0) of the original is left.
inline std::uint32_t mixed(std::uint32_t end, std::uint32_t original, float left) {
    std::uint32_t colour = 0;
    for (int shift = 0; shift < 24; shift += 8) {
        const auto from = static_cast<float>(end >> shift & 0xFF), to = static_cast<float>(original >> shift & 0xFF);
        colour |= static_cast<std::uint32_t>(std::lround(from + (to - from) * left)) << shift;
    }
    return colour;
}
// Its opacity then, 0x80 being full: RAC3 starts at three quarters.
inline int fading_opacity(float left) { return static_cast<int>(left * 96.0f); }

struct Fading {
    Target enemy;
    std::uint32_t tint = 0;
    int kind = 0;       // the weapon's own
    float left = 1.0f;  // down to 0 in a second
    Vec place;
    EnemyBody body;
};

class EnemyFades {
public:
    static constexpr std::size_t kMost = 64;  // RAC3's list

    explicit EnemyFades(FadingEnemies& enemies) : m_enemies(enemies) {}

    bool full() const { return m_all.size() >= kMost; }
    bool has(Target enemy) const;
    // False when it must die its own death.
    bool start(Fading fading);
    // One game tick. Afterwards all() has what still fades.
    void tick(float seconds);
    const std::vector<Fading>& all() const { return m_all; }
    // For a new level, where none of them is left.
    void clear();

private:
    struct Gone {
        Target enemy;
        int ticks;
    };
    static constexpr int kSettleTicks = 3;

    FadingEnemies& m_enemies;
    std::vector<Fading> m_all;
    std::vector<Gone> m_gone;
};

}  // namespace rac3
