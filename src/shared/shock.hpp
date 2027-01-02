// SPDX-License-Identifier: GPL-3.0-or-later
// What RAC3's shock mod does: lightning from an enemy that was hit to one near it, and about the first one
// (weapon_shock_mod, shock_mod_tick and shock_arcs_update). The Shock Blaster and the N60 Storm have it from V4 on.
// RAC3 keeps an enemy shocked for no time at all with these (shock_mod_stats is empty), so each hit strikes one other.
// No engine calls here.
#pragma once

#include <cstddef>
#include <functional>
#include <vector>

#include "shared/damage.hpp"
#include "shared/random.hpp"
#include "shared/targeting.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"

namespace rac3 {

constexpr float kShockReach = 8.0f, kShockDamage = 0.25f;  // units, and the part of the weapon's own damage
constexpr int kShockTicks = 10, kShockStays = 30;
constexpr std::size_t kMostArcs = 48;

// The game's side of it.
class ShockField {
public:
    virtual ~ShockField() = default;
    // What can be hurt.
    virtual std::vector<Body> bodies() = 0;
    // The live enemies in the picture.
    virtual std::vector<Candidate> enemies() = 0;
    // Where to aim at one. False once it is gone.
    virtual bool aim(Target target, Vec& at) = 0;
};

// Lightning from one enemy to the next, or about one.
struct Arc {
    Target source, target;
    Vec from, to;               // its ends, as far as it has come
    Vec from_bend, to_bend;
    int left = 0, reach = 0;    // ticks until it is there, and how many that takes
    int stays = 0;              // and then until it is over
    bool hurts = false;
    bool struck = false;        // in this tick
    float damage = 0.0f;
    Vec from_off, to_off;
    float angle[6] = {}, speed[6] = {}, size[6] = {};
};

class ShockArcs {
public:
    using Hurt = std::function<void(const Body& victim, float damage, Vec from, Vec push)>;

    // Lightning from `who`, which was just hit, to the first other enemy in reach. `damage` is the arc's.
    void strike(const Body& victim, Target who, float damage, Random& random, ShockField& field);
    // Each tick: they go on, and hurt whoever they reach.
    void step(ShockField& field, const Hurt& hurt);
    // After their looks.
    void done() {
        for (Arc& a : m_arcs) a.struck = false;
    }
    void clear() { m_arcs.clear(); }

    const std::vector<Arc>& all() const { return m_arcs; }

private:
    void add(Target source, Target target, Vec from_off, Vec to_off, bool hurts, int reach, int stays, float damage, Random& random,
             ShockField& field);

    std::vector<Arc> m_arcs;
};

// A vector of this length, any way.
Vec any_way(Random& random, float length);

}  // namespace rac3
