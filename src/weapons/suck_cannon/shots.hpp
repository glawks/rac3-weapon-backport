// SPDX-License-Identifier: GPL-3.0-or-later
// What the gun shoots: the things it took in, at V5 as comets. suck_shot_spawn, suck_cannon_shot_update,
// agent_comet_spawn and agent_comet_update (PAL func_L01_003839C8, func_L01_00382CF8 and weapon_upgrade_fx_draw.c in
// rac3-decomp). No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"
#include "weapons/suck_cannon/pace.hpp"

namespace rac3::suck_cannon {

// Classes of both games.
constexpr int kCrate = 500, kAmmoCrate = 0x1FF;
constexpr bool falls_apart(int thing) { return thing == kCrate || thing == kAmmoCrate; }

struct Shot {
    std::uint32_t id = 0;
    int thing = kCrate;            // the moby class of what it was
    std::size_t level = 0;         // the gun's, from 0
    bool comet = false;
    Vec at, velocity;              // units a tick
    Vec x, y, z;                   // the way it is turned: unit vectors
    float size = 0.7f;             // of its full one
    int age = 0;
    Target target;
    std::array<Vec, 3> trail{};    // a comet's
    Vec before;                    // where it was a tick ago
};

// It is over, or it met a wall and goes on.
struct ShotEvent {
    enum class Kind { Ends, Ricochets } kind = Kind::Ends;
    Vec at, normal, velocity;
    int thing = kCrate;
    std::size_t level = 0;
    bool comet = false;
    std::uint32_t id = 0;  // the shot's
};

// What the shots need of the game.
class Field {
public:
    virtual ~Field() = default;
    // The first thing from `from` to `to`, or within `radius` of `from`. The hero does not count.
    virtual bool meets(Vec from, Vec to, float radius, Contact& contact) = 0;
    // Where to aim at it now. False when it is gone.
    virtual bool follow(Target target, Vec& at) = 0;
    // Hurts everything within `reach` of `centre`, and `direct` (a slot, -1 for none) in any case.
    virtual void hurt(Vec centre, float reach, int direct, float damage, Vec way) = 0;
};

class Shots {
public:
    explicit Shots(Pace pace, std::uint32_t seed = 17) : m_pace(pace), m_random(seed) {}

    // `along` is a unit vector, `forward` and `up` the way he stands.
    void shoot(int thing, std::size_t level, Vec muzzle, Vec along, Vec forward, Vec up, Target target);
    // One tick, with `damage` for each.
    void step(float damage, Field& field);
    void clear() { m_all.clear(), m_events.clear(); }

    const std::vector<Shot>& all() const { return m_all; }
    // Of the last step.
    const std::vector<ShotEvent>& events() const { return m_events; }

private:
    bool throw_on(Shot& s, float damage, Field& field);
    bool comet_on(Shot& s, float damage, Field& field);
    void end(const Shot& s, Vec at, Vec normal);

    Pace m_pace;
    Random m_random;
    std::uint32_t m_next = 1;
    std::vector<Shot> m_all;
    std::vector<ShotEvent> m_events;
};

}  // namespace rac3::suck_cannon
