// SPDX-License-Identifier: GPL-3.0-or-later
// How the Flux Rifle fires and what its shots do: flux_scope_update, flux_rifle_shot, flux_shot_update, flux_shot_hit
// and, through the scope, flux_scope_beam_update (PAL func_L01_00344D68, func_L01_00345C08, func_L01_00347348,
// func_L01_003476D8 and func_L01_0037CB68 in rac3-decomp). No engine calls here, so tests can run it.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/damage.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"
#include "weapons/flux_rifle/balance.hpp"
#include "weapons/flux_rifle/gun.hpp"
#include "weapons/flux_rifle/pace.hpp"

namespace rac3::flux_rifle {

constexpr float kShotSpeed = 400.0f;    // units a second
constexpr float kShotReach = 128.0f;    // units
constexpr float kBeamSpeed = 30.0f;     // units a tick, on both discs
constexpr float kBeamSeen = 100.0f;     // units of it that are drawn
constexpr float kMuzzleReach = 1.5f;    // whoever is this close to the muzzle is hurt too
constexpr std::size_t kPierces = 1;     // from V2 on a scoped shot goes through the first enemy
constexpr std::size_t kExplodes = 3;    // from V4 on it blows up
// How far from where it hits the beam hurts.
constexpr float beam_reach(std::size_t level) { return level >= kExplodes ? 2.5f : level >= kPierces ? 0.8f : 0.6f; }

// How he holds the gun this tick. Directions are unit vectors.
struct Stance {
    Vec muzzle, gun;       // and the gun's own place
    Vec aim;               // where it shoots
    bool scoped = false;   // he looks through the scope
    Vec eye, forward;      // and from there, that way
};

struct Trigger {
    bool pressed = false;
    bool may_fire = false;
    int ammo = 0;
    std::size_t level = 0;  // from 0
};

// The game's side of it.
class Field {
public:
    virtual ~Field() = default;
    // The first thing between two places. What goes through `ignored` does not meet that one.
    virtual bool shot(Vec from, Vec to, Target ignored, Contact& contact) = 0;
    virtual std::vector<Body> bodies() = 0;
    virtual std::uint32_t identity(int slot) = 0;
    // Whether the moby in that slot can be hurt at all. A shot goes through any other.
    virtual bool stops(int slot) = 0;
    virtual void hurt(const Body& victim, bool blast, float damage, Vec from, Vec push) = 0;
    // Takes a round. False when it cannot.
    virtual bool spend() = 0;
    virtual void noise(Noise noise) = 0;
};

// A shot in flight, and for a moment after it its trail.
struct Shot {
    std::uint32_t id = 0;
    std::size_t level = 0;
    bool scoped = false;
    float damage = 0.0f;
    Vec muzzle;            // where it left the gun
    Vec start;             // where its trail starts: through the scope, a tick further on
    Vec at, velocity;      // units a tick
    int age = 0;           // ticks it flew
    int left = 0;          // and will at most
    int fade = 0, fades = 1;  // ticks left of its trail, and of how many
    bool over = false;     // it has ended
};

// What goes with a shot through the scope and does most of its work.
struct Beam {
    std::size_t level = 0;
    float damage = 0.0f;
    Vec from, way;         // it is seen from here on
    Vec at;
    int age = 0;           // ticks
    bool spent = false;    // it has hit something
};

// Where a shot hit something, a little before it.
struct Landing {
    Vec at, normal;
    std::size_t level = 0;
};

// The shot of this tick.
struct Flash {
    bool any = false;
    bool scoped = false;
    std::size_t level = 0;
    Vec at;
};

class Rifle {
public:
    explicit Rifle(bool pal) : m_pace{pal} {}

    // Each tick in hand.
    void tick(const Trigger& trigger, const Stance& stance, const Balance& balance, Field& field);
    // Each tick after that, in hand or not: what is in flight, and the hits of this tick.
    void step(Field& field);
    // After its looks: what happened in this tick is over.
    void done();
    void put_away();
    void clear();

    const Stance& stance() const { return m_stance; }
    bool pressed() const { return m_pressed; }     // fire was, in this tick, and takes a round
    bool ready() const { return m_out && m_state == State::Ready; }
    bool aimed() const { return ready() && m_look <= 0; }  // and has looked through the scope for long enough
    bool busy() const { return m_state == State::Fires; }
    const Flash& flash() const { return m_flash; }
    const std::vector<Shot>& shots() const { return m_shots; }
    const std::vector<Beam>& beams() const { return m_beams; }
    const std::vector<Landing>& landings() const { return m_landings; }
    Pace pace() const { return m_pace; }
    int beam_life() const { return m_pace.pal ? 22 : 26; }

private:
    enum class State { Ready, Fires, Loads };
    struct Wound {
        Body victim;
        bool blast;
        float damage;
        Vec from, push;
        bool beam;
    };
    void fire(Field& field);
    bool meets(Shot& s, Vec before, Field& field);
    void strike(const Beam& b, const Contact& met, Field& field);
    void hurt(const Wound& wound);

    Pace m_pace;
    Stance m_stance;
    bool m_out = false, m_pressed = false;
    State m_state = State::Ready;
    int m_wait = 0;        // ticks left of this state
    int m_look = 0;        // and until he may fire through the scope
    std::size_t m_level = 0;
    float m_damage = 0.0f;
    std::uint32_t m_next_id = 1;
    Flash m_flash;
    std::vector<Shot> m_shots;
    std::vector<Beam> m_beams;
    std::vector<Landing> m_landings;
    std::vector<Wound> m_wounds;
};

}  // namespace rac3::flux_rifle
