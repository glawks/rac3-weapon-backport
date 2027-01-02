// SPDX-License-Identifier: GPL-3.0-or-later
// The pods and the agents that come out of them: agent_pod_update, agent_spawn, agent_tick, agent_update and agent_end
// (src/levels/shared in rac3-decomp, with NTSC-U's times from src/us). No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"
#include "weapons/agents_of_doom/balance.hpp"
#include "weapons/agents_of_doom/field.hpp"
#include "weapons/agents_of_doom/pace.hpp"
#include "weapons/agents_of_doom/shots.hpp"
#include "weapons/agents_of_doom/walker.hpp"

namespace rac3::agents_of_doom {

constexpr std::size_t kMostAgents = 8, kAtOnce = 4, kSlots = 4;
constexpr float kPodGravity = 0.00305555575f;  // units a tick a tick

struct Pod {
    std::uint32_t id = 0;
    Vec at, velocity;  // units a tick
    Vec x, y, z;       // the way it is turned: unit vectors
    int left = 0;      // ticks
};

// RAC3's numbers of the movements in the agent's class.
enum class Move { LookAround = 0, Jumps = 1, Walk = 2, Run = 3, Duck = 4, Flip = 5, Fall = 6, Land = 7, Leap = 8, Hover = 9 };

struct Agent {
    enum class Doing { Idles, Wanders, Follows, Chases, Leaps, Appears, Hovers, Drops };

    std::uint32_t id = 0;
    std::size_t level = 0;      // the glove's, from 0
    Walker body;
    Doing doing = Doing::Follows;
    Move move = Move::Run;
    float moved = 0.0f;         // ticks of that movement gone by, at 60 a second
    float pace = 1.0f;          // and how fast it goes
    int slot = -1;              // the place beside the hero it hovers at
    int left = 2000;            // ticks it still has
    int opacity = 128;
    float run = 0.0f, chase = 0.0f;  // units a second

    Target target;              // the enemy it is after
    Vec target_at;
    float aim_height = 0.0f;    // of it
    bool gets_there = false;    // near enough to it
    int chasing = 0;            // ticks left
    Target aims_at;             // the enemy it shoots at
    Vec aims_at_place;
    int ammo = 0, wait = 0;

    Vec way, way_from, way_goal;  // where it goes now, from where, and what for
    bool routed = false;
    bool entered = true;        // the first tick of what it is doing
    float landing = 0.0f, leap_from = 0.0f, rise = 0.0f;  // heights, and the speed upwards
    float leap_left = 0.0f, leap_speed = 0.0f;            // along the ground: units, and units a tick
    bool leaps_up = false;
    int timer = 0;
    float drift = 0.0f;         // its speed while it hovers
    float bob = 0.0f, bobs = 0.0f;
    Vec drop_to;
    int next_step = 0;

    bool flying() const { return slot >= 0 || doing == Doing::Drops; }
    bool jets() const { return flying() || doing == Doing::Idles || doing == Doing::Leaps; }
    bool angry() const { return doing == Doing::Chases; }
};

struct AgentEvent {
    enum class Kind { PodOpens, PodSinks, Ends } kind;
    Vec at;
    std::size_t level = 0;  // of an agent that ends
};

// Where a part of an agent is now, in units from its own place, x being ahead of it and y its left.
class Parts {
public:
    enum Part { Jet, Head, LeftRocket, RightRocket, Gun, Count };
    // `ticks` of a movement at 60 a second.
    virtual ~Parts() = default;
    virtual Vec at(Part part, Move move, float ticks) const = 0;
};

class Agents {
public:
    Agents(Pace pace, const Parts& parts, std::uint32_t seed = 29) : m_pace(pace), m_parts(parts), m_random(seed), m_shots(pace) {}

    // `velocity` in units a tick.
    void throw_pod(Vec from, Vec velocity);
    // V4 and V5: one for each free place beside the hero. False when there is none.
    bool deploy(std::size_t level, const Master& master, Field& field);
    // How many are out, pods not counted.
    std::size_t out() const { return m_agents.size(); }

    // One tick. `level` is the glove's now, as all agents have it in RAC3.
    void step(std::size_t level, const Balance& balance, const Master& master, Field& field);
    void clear();

    const std::vector<Pod>& pods() const { return m_pods; }
    const std::vector<Agent>& agents() const { return m_agents; }
    const Shots& shots() const { return m_shots; }
    const std::vector<AgentEvent>& events() const { return m_events; }  // of the last step
    int shared_ammo() const { return m_shared; }
    // Where a part of it is in the level.
    Vec part(const Agent& agent, Parts::Part part) const;

private:
    struct Claim {
        Target target;
        int left;
    };
    using Doing = Agent::Doing;

    void spawn(Vec at, std::size_t level, const Master& master, Field& field);
    void open(const Pod& pod, std::size_t level, const Master& master, Field& field);
    bool step(Pod& pod, Field& field, bool& opens);
    // False when it is over.
    bool step(Agent& a, const Balance& balance, const Master& master, Field& field);
    bool walk(Agent& a, const Master& master, Field& field);
    bool leap(Agent& a, Field& field);
    void idle(Agent& a, const Master& master);
    void hover(Agent& a, const Master& master, Field& field);
    void drop(Agent& a, Field& field);
    void shoot(Agent& a, const Balance& balance, Field& field);
    void seek(Agent& a, Field& field);
    void follow_way(Agent& a, Vec goal, float aim_height, const Walker::Gait& gait, Field& field);
    void wander_goal(Agent& a, const Master& master);
    void blow_up(const Agent& a, const Balance& balance, const Master& master, Field& field);
    void start(Agent& a, Doing doing);
    void play(Agent& a, Move move);
    void keep_apart(Field& field);
    const Foe* nearest(Vec from, float range, float steepest, float heading, bool unclaimed, const std::vector<Foe>& foes) const;
    static const Foe* find(Target target, const std::vector<Foe>& foes);
    int free_slot() const;

    Pace m_pace;
    const Parts& m_parts;
    Random m_random;
    Shots m_shots;
    std::vector<Pod> m_pods;
    std::vector<Agent> m_agents;
    std::vector<Claim> m_claims;
    std::vector<AgentEvent> m_events;
    std::array<Vec, kSlots> m_places{};
    int m_shared = 0;  // rounds all of V4's or V5's have together
    int m_ticks = 0;
    std::uint32_t m_next = 1;
};

// The four places around the hero: hero_slots_update.
std::array<Vec, kSlots> places_beside(const Master& master);

}  // namespace rac3::agents_of_doom
