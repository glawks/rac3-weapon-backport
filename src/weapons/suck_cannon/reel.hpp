// SPDX-License-Identifier: GPL-3.0-or-later
// What the gun takes in, on its way and inside: suck_crate_grab, suck_cannon_reel_in and suck_held_take (PAL
// func_L01_003631C8, func_L01_00363690 and func_L01_00363170 in rac3-decomp). No engine calls here.
#pragma once

#include <cstddef>
#include <vector>

#include "shared/pose.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"
#include "weapons/suck_cannon/pace.hpp"
#include "weapons/suck_cannon/vortex.hpp"

namespace rac3::suck_cannon {

// Something that can be taken in.
struct Prey {
    Target target;
    bool crate = false;
    int thing = 0;         // its moby class
    Vec centre;
    float radius = 0.0f;   // of its bounding sphere
};

// What the reel needs of the game.
class Catcher {
public:
    virtual ~Catcher() = default;
    // Everything that could be taken now. Nothing that is on its way already.
    virtual std::vector<Prey> prey() = 0;
    // Holds it still, or for an enemy makes the kill the gun's. `parts` gets where its parts are, the leading one first.
    virtual bool take(const Prey& prey, std::vector<Pose>& parts) = 0;
    // Moves it. False once the game has it back, or it broke.
    virtual bool put(const Prey& prey, const std::vector<Pose>& parts) = 0;
    // It is in.
    virtual void swallow(const Prey& prey) = 0;
};

class Reel {
public:
    explicit Reel(Pace pace) : m_pace(pace) {}

    // One look for something to take, at four balls along the vortex.
    void grab(const Vortex& vortex, std::size_t capacity, Catcher& catcher);
    // One tick of all that is on its way. `muzzle` is where it goes in.
    void tick(Vec muzzle, Catcher& catcher);
    bool reeling() const { return !m_coming.empty(); }

    // The classes of what is inside, the first one in first.
    const std::vector<int>& held() const { return m_held; }
    // Takes out the first. False when there is none.
    bool take_out(int& thing);
    // For rounds that came some other way, or went.
    void put_in(int thing) { m_held.push_back(thing); }
    void lose_last() { if (!m_held.empty()) m_held.pop_back(); }
    void forget() { m_coming.clear(); }
    void empty() { m_coming.clear(), m_held.clear(); }

private:
    struct Coming {
        Prey prey;
        std::vector<Pose> parts;
        float speed = 0.0f;
    };
    Pace m_pace;
    std::vector<Coming> m_coming;
    std::vector<int> m_held;
};

}  // namespace rac3::suck_cannon
