// SPDX-License-Identifier: GPL-3.0-or-later
// What the Infector shoots: infector_blob_spawn and infector_blob_update for V1 to V4, and infecto_bomb_*, infecto_burst_*
// and infecto_small_blob_* for V5 (NTSC-U func_L01_003DE4F0 and others in rac3-decomp). No engine calls here, so tests
// can run it.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/bounce.hpp"
#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"
#include "weapons/infector/balance.hpp"
#include "weapons/infector/pace.hpp"

namespace rac3::infector {

enum class Noise { Shot, Empty, Bounce, Burst, BombBurst, SmallBurst, Count };

// Somebody or something a shot can reach.
struct Near {
    Target target;         // for an enemy of several parts the one that leads
    Vec place, aim;        // where it stands, and where to aim at it
    float health = 0.0f;
    bool breakable = false;
    bool seen = true;      // in the picture
    bool infected = false;
    bool immune = false;   // a boss: a shot bursts on it and no more
};

// The game's side of it.
class Field {
public:
    virtual ~Field() = default;
    virtual Swept sweep(const Sweep& sweep) = 0;
    // The live enemies and the breakable things that a ball touches, the nearest first.
    virtual std::vector<Near> near(Vec centre, float reach) = 0;
    // Infects one for `ticks`, or anew.
    virtual void infect(const Near& victim, int ticks) = 0;
    // Hits whatever is breakable in reach.
    virtual void smash(Vec centre, float reach) = 0;
    virtual void noise(Noise noise, Vec at) = 0;
};

struct Blob {
    enum class Kind {
        Ball,   // V1 to V4's, and five from V5's burst
        Bomb,   // V5's
        Small,  // one from V5's burst
    };
    std::uint32_t id = 0;
    Kind kind = Kind::Ball;
    Vec at, velocity;      // units a tick
    int left = 0;          // ticks. Only a Ball has an end
    int quiet = 0;         // ticks until its next bounce is heard
    float size = 0.0f;     // the scale of its model
    Vec x, y, z;           // its axes
    Vec spin_axis;
    float spin = 0.0f;     // radians a tick

    float shadow() const { return kind == Kind::Ball ? 0.4f : kind == Kind::Bomb ? 1.0f : 0.2f; }
};

// Where V5's bomb went off. It goes on for a while, as a sight only.
struct Burst {
    Vec at;
    int left = 0;
    bool fresh = true;     // of this tick
};

struct End {               // of a Ball, a Bomb or a Small, in this tick
    Blob::Kind kind;
    Vec at;
};

// The ticks an enemy is infected for: weapon damage / health * 600, on PAL too.
int infection_ticks(float power, float health);

class Blobs {
public:
    explicit Blobs(bool pal, std::uint32_t seed = 1) : m_pace{pal}, m_random(seed) {}

    // `direction` is a unit vector.
    void shoot(Vec from, Vec direction);
    // V5's. `velocity` is for a tick.
    void throw_bomb(Vec from, Vec velocity);

    // One tick. `eye` is the camera: V5's small blob flies towards it.
    void step(std::size_t level, const Balance& balance, Vec eye, Field& field);
    void clear();

    const std::vector<Blob>& blobs() const { return m_blobs; }
    const std::vector<Burst>& bursts() const { return m_bursts; }
    const std::vector<End>& ends() const { return m_ends; }
    const Pace& pace() const { return m_pace; }

    static constexpr float kBallSpeed = 0.2f;                     // units a tick, on PAL too
    static constexpr float kBombGravity = 0.00333333341f;
    static constexpr int kBurstTicks = 70;

private:
    Blob made(Blob::Kind kind, Vec at, Vec velocity);
    // Both return whether it is over.
    bool roll(Blob& b, float power, const Balance& balance, Field& field);
    bool fall(Blob& b, Field& field);
    void burst(Vec at, float power, Vec eye, Field& field);
    void turn(Blob& b) const;

    Pace m_pace;
    Random m_random;
    std::uint32_t m_next_id = 1;
    std::vector<Blob> m_blobs, m_new;
    std::vector<Burst> m_bursts;
    std::vector<End> m_ends;
};

}  // namespace rac3::infector
