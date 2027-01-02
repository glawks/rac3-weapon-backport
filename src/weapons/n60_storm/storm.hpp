// SPDX-License-Identifier: GPL-3.0-or-later
// How the N60 Storm fires and what its bullets do: n60_update with n60_bullet_update, and for V5 n90_update with
// n90_bullet_spawn and n90_bullet_update (NTSC-U func_L01_003A5928, func_L01_0035B390, func_L01_00322E68,
// func_L01_00384068 and func_L01_00384338 in rac3-decomp). No engine calls here, so tests can run it.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/damage.hpp"
#include "shared/random.hpp"
#include "shared/repeat_hits.hpp"
#include "shared/shock.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"
#include "weapons/n60_storm/balance.hpp"
#include "weapons/n60_storm/gun.hpp"

namespace rac3::n60_storm {

// The ticks that differ between the discs, which both games count in their own frames.
struct Timing {
    float second;       // ticks in one
    int interval;       // from shot to shot, V1 to V4
    int last_interval;  // V5's
    int life;           // of a bullet, V1
    int late_life;      // V2 to V4
    int fade;           // of the tail of V5's, once it is over
    int forgets;        // ticks without a hit, after which the gun hurts the same one again
};
constexpr Timing timing(bool pal) { return pal ? Timing{50.0f, 12, 8, 26, 38, 5, 7} : Timing{60.0f, 14, 10, 31, 46, 6, 9}; }
constexpr float kLastSpeed = 60.0f;              // units a second, V5's. The others' is 60 to 80, at random
constexpr int kMostBounces = 8;                  // V5's
constexpr std::size_t kTail = 20;                // places, V5's
constexpr std::uint32_t kStopsAll = 502;         // the one class of crate V5's bullets end on

// How he holds the gun this tick. Directions are unit vectors.
struct Stance {
    std::array<Vec, 2> muzzles;  // it fires from one, then from the other
    Vec gun;                     // the gun's own place
    Vec x, y, z;                 // and its axes: the barrel points along -y
    Vec aim;                     // where it shoots
    Target target;               // the enemy it is pointed at, if any
    Vec target_at;               // where to aim at that one
    bool free_aim = false;       // he aims himself: the target does not turn the shot
};

struct Trigger {
    bool held = false, pressed = false;
    bool may_fire = false;
    int ammo = 0;
    std::size_t level = 0;       // from 0
};

// The game's side of it.
class Field : public ShockField {
public:
    // The first thing between two places.
    virtual bool shot(Vec from, Vec to, Contact& contact) = 0;
    // The identity of the one in a slot: its class is the upper half.
    virtual std::uint32_t identity(int slot) = 0;
    // Where to aim at a live enemy, in the picture or not. False once it is dead or gone.
    virtual bool follow(Target target, Vec& aim) = 0;
    virtual void hurt(const Body& victim, float damage, Vec from, Vec push) = 0;
    // Takes a round. False when it cannot.
    virtual bool spend() = 0;
    virtual void noise(Noise noise) = 0;
};

struct Bullet {
    std::uint32_t id = 0;
    std::size_t level = 0;
    Vec at, before;              // now and a tick ago
    Vec velocity;                // units a tick
    int age = 0, left = 0;       // ticks
    float roll = 0.0f;           // radians, for its looks
    float flown = 0.0f;          // units
    float damage = 0.0f;
    int bounces = 0;
    Target target;
    bool over = false;           // it has hit something
    std::vector<Vec> tail;       // V5's: its last places, the newest first

    bool last() const { return level + 1 == kLevels; }
};

// What happened in a tick, for its looks.
struct Event {
    enum class Kind {
        Blast,    // V1's, a tick after it hit something
        Glance,   // V1 to V4's, off something or at its end
        Impact,   // V5's
        Fizzle,   // V5's, at its end
    };
    Kind kind;
    Vec at, normal;
    std::size_t level = 0;
    int bounces = 0;
    bool small = false;          // V5's on an enemy
};

// The shot of this tick.
struct Flash {
    bool any = false;
    int side = 0;                // which muzzle
    Vec at;
};

class Storm {
public:
    explicit Storm(bool pal, std::uint32_t seed = 1)
        : m_time(timing(pal)), m_random(seed), m_hits(timing(pal).forgets), m_arc_hits(timing(pal).forgets) {}

    // Each tick in hand.
    void tick(const Trigger& trigger, const Stance& stance, const Balance& balance, Field& field);
    // Each tick after that, in hand or not: the bullets, the lightning, and the hits of this tick.
    void step(Field& field);
    // After its looks: what happened in this tick is over.
    void done();
    void put_away();
    void clear();

    const Stance& stance() const { return m_stance; }
    bool last() const { return m_last; }           // it is V5's gun
    bool firing() const { return m_firing; }       // fire is held, and there is something to fire
    const Flash& flash() const { return m_flash; }
    const std::vector<Bullet>& bullets() const { return m_bullets; }
    const std::vector<Event>& events() const { return m_events; }
    const std::vector<Arc>& arcs() const { return m_arcs.all(); }
    const Timing& times() const { return m_time; }

private:
    void fire(const Trigger& t, float damage);
    // Both return whether it is gone.
    bool fly(Bullet& b, Field& field);
    bool fly_last(Bullet& b, Field& field);
    void hurt(const Bullet& b, const Contact& met, float reach, Vec push, Field& field);
    void shock(const Bullet& b, const Contact& met, Field& field);
    const Body* body(int slot) const;

    Timing m_time;
    Random m_random;
    Stance m_stance;
    bool m_last = false, m_firing = false, m_clicks = false;
    int m_wait = 0, m_side = 0;
    std::uint32_t m_next_id = 1;
    Flash m_flash;
    std::vector<Bullet> m_bullets;
    std::vector<Event> m_events;
    std::vector<Body> m_bodies;  // in this tick
    ShockArcs m_arcs;
    RepeatHits m_hits, m_arc_hits;  // the lightning is another attacker than the gun in RAC3
};

}  // namespace rac3::n60_storm
