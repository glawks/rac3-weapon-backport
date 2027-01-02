// SPDX-License-Identifier: GPL-3.0-or-later
// The Holo Shield Glove's shields: holo_shield_spawn and holo_shield_update, with what they do to enemies near them
// (holo_links_update, holo_drain_update, holo_pulse_update; rac3-decomp). No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

#include "shared/damage.hpp"
#include "shared/lightning.hpp"
#include "shared/random.hpp"
#include "shared/targeting.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"
#include "weapons/holo_shield/balance.hpp"
#include "weapons/holo_shield/pace.hpp"
#include "weapons/holo_shield/size.hpp"

namespace rac3::holo_shield {

constexpr std::size_t kMostShields = 4;            // holo_shield_slots
constexpr float kShieldGravity = 0.00305555575f;   // units a tick a tick, of 60
constexpr float kFullWidth = 2.0f, kFullHeight = 1.2f;  // the lengths its axes grow to

enum class Noise { Unfold, Hit };

// Where the hero is and how he does.
struct Master {
    Vec at, forward, side, up;
    int health = 0, most_health = 0;
};

struct Foe {
    Target target;
    Vec place, aim;  // where it stands and where to aim at it
    Vec centre;      // of its bounding sphere
    float radius = 0.0f;
};

// The game's side of it.
class Field {
public:
    virtual ~Field() = default;
    // The first thing on the way, be it the level or a moby that can be hit.
    virtual bool meets(Vec from, Vec to, Contact& contact) = 0;
    // The live enemies there are, asked once a tick.
    virtual const std::vector<Foe>& foes() = 0;
    // Something of the level's a shield can ride on: who it is, and where it is now. Not for creatures.
    virtual Target ground(int slot) = 0;
    virtual bool follow(Target ground, Vec& at) = 0;
    virtual void hurt(int slot, std::uint32_t mask, float damage, Vec from, Vec way) = 0;
    virtual void hurt_around(Vec centre, float reach, float damage, Vec way) = 0;
    // One more of health. False when he has all.
    virtual bool heal() = 0;
    virtual void noise(Noise noise, Vec at) = 0;
};

struct Link {
    Target to;          // an enemy
    bool hero = false;  // or the hero
    int left = 0;       // ticks
    Vec end;
    bool drawn = false;  // in this tick
    std::array<float, 6> angle{}, speed{}, size{};
};

struct Shield {
    enum class State { Flies, Lands, Unfolds, Stands, Struck, Folds };
    std::uint32_t id = 0;
    State state = State::Flies;
    Vec at, before, velocity;
    Vec x, y, z;             // unit vectors: out of its face, along it and up
    Vec foot;                // where it came down
    float width = 0.05f, height = 0.05f;
    int age = 0;             // ticks in the air, or standing
    int struck = 0;          // what is left of the time a hit takes
    int hits = 0;            // that it can still stop
    int charge = 0;          // hits it has taken since its last lightning
    float alarm = 0.0f;      // angle: it blinks in its last seconds
    Target ground;
    Vec ground_was;
    std::vector<Link> links;
    int drain = 0, heal = 0;  // ticks until the next
    bool heals = false;       // in this tick

    bool whole() const { return state == State::Stands || state == State::Struck; }
    Vec rim(int point) const;  // 0 to 11: of the edge of its mesh
};

// V5's.
struct Pulse {
    std::uint32_t id = 0;
    Vec tail, head, way;  // `way` is a unit vector
    int age = 0;
    float reach = 0.0f;
    bool shown = false;
    float strength = 1.0f;
};
// V3's and V4's.
struct Bolt : Lightning {
    Target target;
    float damage = 0.0f;
};
// Where a pulse has hit, for its looks.
struct Burst {
    Vec at;
};

class Shields {
public:
    explicit Shields(Pace pace, std::uint32_t seed = 5) : m_pace(pace), m_random(seed) {}

    std::size_t out() const { return m_all.size(); }
    void throw_one(Vec from, Vec velocity, const Master& master, const Balance& balance);
    // An enemy's shot has met it. Does nothing while it cannot be hit.
    void strike(std::uint32_t id);
    // Each tick.
    void step(std::size_t level, const Balance& balance, const Master& master, Field& field, const std::function<void(const Glint&)>& spark);
    void clear();

    const std::vector<Shield>& all() const { return m_all; }
    const std::vector<Pulse>& pulses() const { return m_pulses; }
    const std::vector<Bolt>& bolts() const { return m_bolts; }
    const std::vector<Burst>& bursts() const { return m_bursts; }  // of this tick

private:
    struct Claim {
        Target who;
        int left;
    };
    bool fly(Shield& s, const Balance& balance, Field& field);
    void unfold(Shield& s);
    void answer(Shield& s, std::size_t level, const Balance& balance, Field& field);
    void link(Shield& s, Link to, int ticks);
    void drain(Shield& s, const Balance& balance, const Master& master, Field& field);
    bool go_on(Pulse& p, const Balance& balance, Field& field);
    void step_bolts(Field& field, const std::function<void(const Glint&)>& spark);

    Pace m_pace;
    Random m_random;
    std::vector<Shield> m_all;
    std::vector<Pulse> m_pulses;
    std::vector<Bolt> m_bolts;
    std::vector<Burst> m_bursts;
    std::vector<Claim> m_claims;
    std::uint32_t m_next = 1;
};

}  // namespace rac3::holo_shield
