// SPDX-License-Identifier: GPL-3.0-or-later
// The Disc Blade Gun's discs in flight: RAC3's blade_disc_spawn (func_L01_003706F0) and blade_disc_update
// (func_L01_00370A48, NTSC-U func_L01_0036FA78). A disc bounces off walls, homes in on an enemy, and from V3
// on goes through enemies, from one to the next. V5's split.
// No engine calls here, so tests can run it. Levels count from 0, as RAC3's do.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"

namespace rac3::disc_blade {

constexpr float kSpeed = 0.35f, kLastSpeed = 0.7f;  // units a tick, up to V4 and at V5
constexpr float kNear = 10.0f;                      // units: how far off the next enemy may be
constexpr float kTouch = 1.0f;                      // units around it that a disc hurts
constexpr int kMostSplit = 15;                      // V5 discs in the air, from which on none splits
constexpr std::size_t kMostClaims = 32;
constexpr int kClaim = 500;                         // ticks

// What RAC3 counts in ticks. PAL's 50 a second and NTSC-U's 60 have their own numbers.
struct Pace {
    float rate;          // ticks a second
    float fall;          // units a tick a tick
    int fall_ticks;
    int life, long_life; // the tick a disc ends on, up to V3 and from V4 on
};
constexpr Pace kPal = {50.0f, 0.0064f, 32, 168, 334};
constexpr Pace kNtsc = {60.0f, 0.00444444455f, 38, 201, 401};

struct Disc {
    std::uint32_t id = 0;
    std::size_t level = 0;
    Vec position, before;        // now and a tick ago
    Vec velocity;                // units a tick
    Vec flat;                    // its level part, of length 1: what its plane turns around
    Vec forward, side, normal;   // unit vectors: the model's x, y and z
    float scale = 0.019f;
    bool other_way = false;      // its plane's turn
    float phase = 0.0f;          // radians, of its glows
    int age = 0;                 // ticks
    int splits = 0;
    Target target;               // what it homes in on
    Target through;              // what it is going through: it does not meet that
    bool over = false;           // bursts at its next tick
};

// What a disc met.
struct Meeting {
    enum class Kind { Level, Moby, Breakable, Enemy };
    Kind kind = Kind::Level;
    Vec point, normal;
    Target moby;  // unless it is the level
};

// The game's side of it.
class Arena {
public:
    virtual ~Arena() = default;
    // The first thing between two places, but the hero, his gun and `ignored`.
    virtual bool meet(Vec from, Vec to, Target ignored, Meeting& meeting) = 0;
    // The first of the level alone, and its normal.
    virtual bool wall(Vec from, Vec to, Vec& normal) = 0;
    // Where to aim at `target`. False once it is dead, gone or cannot be hit.
    virtual bool chase(Target target, Vec& aim) = 0;
    // The live enemies within `reach`, in the game's own order.
    virtual std::vector<Target> enemies(Vec centre, float reach) = 0;
    // Hurts what is within `reach` of `at`, and `met` too if it is one. Whether there was anything.
    virtual bool hurt(Vec at, float reach, float damage, Vec shove, Target met) = 0;
    // A disc met something and flies on.
    virtual void glance(const Disc& disc, const Meeting& meeting) = 0;
    // It is over, where it is.
    virtual void burst(const Disc& disc) = 0;
};

class Discs {
public:
    explicit Discs(const Pace& pace, std::uint32_t seed = 1) : m_pace(pace), m_random(seed) {}

    // `side` is the hero's own. In first person `camera_up` is the camera's, and null otherwise.
    void launch(std::size_t level, Vec from, Vec velocity, Vec side, const Vec* camera_up, Target target);

    // One game tick. `level` and `damage` are the weapon's now. `aiming` is for first person.
    void tick(Vec hero, Vec hero_side, bool aiming, std::size_t level, float damage, Arena& arena);

    const std::vector<Disc>& all() const { return m_all; }
    void clear();

private:
    struct Claim {
        Target enemy;
        int ticks;
    };

    Disc& add(std::size_t level, Vec from, Vec velocity, Target target);
    void fly(Disc& d, Vec hero, Vec hero_side, bool aiming, std::size_t level, float damage, Arena& arena);
    void meet(Disc& d, const Meeting& met, Vec hero_side, std::size_t level, float damage, Arena& arena);
    void split(Disc& d, std::size_t level, Vec hero_side);
    void turn_to_next(Disc& d, bool claims, Arena& arena);
    bool claimed(Target enemy) const;
    int below(int count) { return m_random.whole(0, count - 1); }
    int last_level_discs() const;

    Pace m_pace;
    Random m_random;
    std::vector<Disc> m_all, m_new;
    std::vector<Claim> m_claims;
    std::uint32_t m_last_id = 0, m_ticks = 0;
};

}  // namespace rac3::disc_blade
