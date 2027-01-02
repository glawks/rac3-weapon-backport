// SPDX-License-Identifier: GPL-3.0-or-later
// The enemies that are infected, and what comes of it: enemy_infection_update (NTSC-U func_L01_0044F5E8 in rac3-decomp)
// with the part of RAC3's targeting that has such an enemy go for the others. No engine calls here.
#pragma once

#include <cstddef>
#include <vector>

#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"
#include "weapons/infector/balance.hpp"
#include "weapons/infector/pace.hpp"

namespace rac3::infector {

struct Patient {  // how an enemy is
    Target enemy;
    Vec place;
    float health = 0.0f, most_health = 0.0f;
};

// The game's side of it.
class Ward {
public:
    virtual ~Ward() = default;
    // False once it is dead or gone.
    virtual bool look(Target enemy, Patient& out) = 0;
    // Every live enemy that could be gone for.
    virtual std::vector<Patient> everyone() = 0;
    virtual void weaken(Target enemy, float health) = 0;  // sets its health
    // A hit nobody survives, as the weapon's own.
    virtual void kill(Target enemy) = 0;
};

struct Infected {
    Target enemy;
    Vec place;
    int left = 0;       // ticks of it
    int age = 0;
    Target prey;        // none when there is nobody but the hero
    Vec prey_place;
    int hunt = 0;       // ticks since it first went for somebody else
    int dying = 0;      // ticks since it was told to die
};

class Infections {
public:
    explicit Infections(bool pal, std::uint32_t seed = 3) : m_pace{pal}, m_random(seed) {}

    void infect(Target enemy, Vec place, int ticks);
    void step(const Balance& balance, Ward& ward);
    void clear() { m_all.clear(); }

    const std::vector<Infected>& all() const { return m_all; }
    const Infected* find(Target enemy) const;

    // RAC3 has each kind of enemy look as far as it always does. RAC2's do not say how far that is.
    static constexpr float kSight = 40.0f;   // approximation
    static constexpr float kHeight = 10.0f;  // up or down: RAC3's

private:
    void choose(Infected& i, const std::vector<Patient>& everyone) const;

    Pace m_pace;
    Random m_random;
    std::vector<Infected> m_all;
};

}  // namespace rac3::infector
