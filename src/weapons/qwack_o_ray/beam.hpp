// SPDX-License-Identifier: GPL-3.0-or-later
// Whom the ray is on and how long that one still holds out: qwack_update and qwack_beam_target (src/us and src/levels in
// rac3-decomp). No engine calls here.
#pragma once

#include <cstddef>
#include <functional>
#include <vector>

#include "shared/targeting.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"
#include "weapons/qwack_o_ray/balance.hpp"
#include "weapons/qwack_o_ray/pace.hpp"

namespace rac3::qwack_o_ray {

struct Pick {
    Target target;
    Vec aim;       // where to aim at it
    float radius = 0.0f;
    float health = 0.0f, full = 0.0f;
    Vec place;
};

// Whom it goes to: an enemy right in front of him first, then the nearest one in the cone, or the one it is on already.
// `faces` is the way his body faces. Null for none.
const Pick* choose(Vec from, Vec aim, Vec faces, const std::vector<Pick>& all, Target on, const std::function<bool(const Pick&)>& sees);

// What it needs of the game, so that tests can stand in for it.
class Game {
public:
    virtual ~Game() = default;
    // Whether the level is being played. The trigger comes in menus, scenes and a level's first tick too,
    // when the game's collision and mobys must not be asked.
    virtual bool playing() = 0;
    // Keeps the stock gun it borrows the look of from marking targets, for this tick.
    virtual void hide_stock_targeting() = 0;
    // Whether the hero is in a state where guns fire.
    virtual bool may_fire() = 0;
    // In first person.
    virtual bool aiming() = 0;
    // Whom it would go to now, `on` being the one it is on.
    virtual bool pick(Target on, Pick& best) = 0;
    // Whether it can still be turned into something.
    virtual bool alive(Target target) = 0;
    // A tick of shining, on `target` if there is one. `left` of its health is left, 0 to 1.
    virtual void shine(Target target, float left, std::size_t level) = 0;
    // Its time has come.
    virtual void turn_into_a_duck(Target target, std::size_t level) = 0;
};

struct Trigger {
    bool held = false;
    std::size_t level = 0;  // from 0
};

class Beam {
public:
    explicit Beam(Pace pace) : m_pace(pace) {}
    void tick(const Trigger& trigger, const Balance& balance, Game& game);
    // Out of his hand, or let go.
    void put_away() { m_on = {}, m_locked = 0, m_left = m_full = 0.0f; }
    Target on() const { return m_on; }

private:
    Pace m_pace;
    Target m_on;
    float m_left = 0.0f, m_full = 0.0f;  // health
    int m_locked = 0;                    // ticks it stays on this one
    int m_looks = 0;                     // ticks in first person before it shines
};

}  // namespace rac3::qwack_o_ray
