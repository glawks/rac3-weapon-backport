// SPDX-License-Identifier: GPL-3.0-or-later
// How an agent walks: walker_step, agent_path_find, agent_take_goal_if_clear and agent_drop_check (PAL
// collision_material_is_hazard.c in rac3-decomp), on RAC2's ground. No engine calls here.
#pragma once

#include "shared/vec.hpp"
#include "weapons/agents_of_doom/field.hpp"
#include "weapons/agents_of_doom/pace.hpp"

namespace rac3::agents_of_doom {

// The games' approach_eased: `value` goes to `goal` with a speed that grows by `gain` a tick, is at most `most`, and falls
// by `brake` in time to stop there.
void ease(float& value, float& speed, float goal, float gain, float brake, float most);
// angle_approach: the same the shorter way round, in radians.
void turn_to(float& angle, float& speed, float goal, float gain, float brake, float most);

class Walker {
public:
    struct Gait {
        float gain, most;  // units a tick a tick, and a tick
    };
    enum class Edge { None, Jump, Nowhere };

    explicit Walker(Pace pace = {}) : m_pace(pace) {}

    void place(Vec at, float heading);
    // One tick towards `goal`, where it stops `short_of` it.
    void step(Vec goal, const Gait& gait, float short_of, Field& field);
    // Moved by this much, short of a wall.
    void move(Vec by, Field& field);
    // Pushed out of another's way, but not off its ground.
    void push(Vec by, Field& field);
    // One tick without a step: it stays on its ground, or falls.
    void stand(Field& field);
    void face(Vec goal);           // quickly
    void face_slowly(Vec goal);    // as it wanders
    void face_as_hero(Vec goal);   // a hovering one without an enemy

    // Where to go to get to `goal` from here: there, or beside what is between.
    Vec way(Vec goal, float aim_height, Field& field) const;
    bool straight(Vec goal, Field& field) const;
    // What is on its way to `goal`: RAC3 looks one unit ahead for a drop, and nine for ground to jump to. `landing` is the
    // first of that ground.
    Edge edge(Vec goal, Field& field, Vec& landing) const;

    Vec at;
    float heading = 0.0f;
    float speed = 0.0f;

private:
    void settle(Field& field);

    Pace m_pace;
    float m_turning = 0.0f, m_fall = 0.0f;
};

inline float flat_distance(Vec a, Vec b) { return std::hypot(a.x - b.x, a.y - b.y); }

}  // namespace rac3::agents_of_doom
