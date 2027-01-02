// SPDX-License-Identifier: GPL-3.0-or-later
// What the agents shoot, and how they end: V2 to V4's bullets, V5's small rockets, the comet V2 to V4 turn into and V5's
// Dread blast. enemy_bullet_update, small_missile_flight, agent_comet_update and dread_blast_update (src/levels/shared in
// rac3-decomp). No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"
#include "weapons/agents_of_doom/field.hpp"
#include "weapons/agents_of_doom/pace.hpp"

namespace rac3::agents_of_doom {

struct Bullet {
    Vec at, before, velocity;  // units a tick
    std::size_t level = 1;     // the glove's, from 0
    float damage = 0.0f;
    float gone = 0.0f;         // units
    int age = 0;
};

struct Rocket {
    std::uint32_t id = 0;
    Vec at, before, way;       // a unit vector
    float speed = 0.0f, most = 0.0f, gain = 0.0f;  // units a tick
    float damage = 0.0f;
    float turning = 0.0f;
    Target target;
    Vec aim, off;              // where it last was, and how far beside it this one aims
    int age = 0;
    std::array<Vec, 8> trail{};
};

struct Comet {
    Vec at, velocity;
    float damage = 0.0f;
    int age = 0;
    std::array<Vec, 3> trail{};
};

struct Dread {
    Vec at;
    float damage = 0.0f;
    int age = 0;  // ticks
};

// Something that ended, for the effects.
struct ShotEvent {
    enum class Kind { BulletHit, RocketHit, CometHit, DreadStarts } kind;
    Vec at, normal;
    std::size_t level = 0;
};

class Shots {
public:
    explicit Shots(Pace pace, std::uint32_t seed = 31) : m_pace(pace), m_random(seed) {}

    void bullet(Vec from, Vec to, std::size_t level, float damage);
    void rocket(Vec from, Vec along, Target target, Vec aim, float damage);
    void comet(Vec from, Vec along, float damage);
    void dread(Vec at, float damage);  // one at a time: a new one takes the last one's place
    void step(Field& field);
    void clear();

    const std::vector<Bullet>& bullets() const { return m_bullets; }
    const std::vector<Rocket>& rockets() const { return m_rockets; }
    const std::vector<Comet>& comets() const { return m_comets; }
    const Dread* dread() const { return m_dreading ? &m_dread : nullptr; }
    const std::vector<ShotEvent>& events() const { return m_events; }  // of the last step
    int dread_grows() const { return m_pace.ticks(20); }
    int dread_lasts() const { return m_pace.ticks(60); }

private:
    bool step(Bullet& b, Field& field);
    bool step(Rocket& r, Field& field);
    bool step(Comet& c, Field& field);

    Pace m_pace;
    Random m_random;
    std::vector<Bullet> m_bullets;
    std::vector<Rocket> m_rockets;
    std::vector<Comet> m_comets;
    bool m_dreading = false;
    Dread m_dread;
    std::vector<ShotEvent> m_events, m_next_events;
    std::uint32_t m_next = 1;
};

}  // namespace rac3::agents_of_doom
