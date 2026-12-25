// SPDX-License-Identifier: GPL-3.0-or-later
// What the Annihilator fires: its rockets, the mines they throw from V2 to V4 and the small rockets of the
// Decimator. After annihilator_missile_update, bouncer_bomblet_update and small_missile_flight, NTSC-U's
// (func_L01_00396A20, func_L01_0031E488 and func_L01_00343330 in rac3-decomp's src/us). No engine calls here.
//
// Its numbers are RAC3's, a tick being one of 60 a second. Where ticks are longer the steps are as well.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/bounce.hpp"
#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"
#include "weapons/annihilator/balance.hpp"

namespace rac3::annihilator {

struct Rocket {
    std::uint32_t id = 0;     // no two shots have the same
    Vec at, before;
    Vec way;                  // unit vector: it flies straight, whatever it was fired at
    float life = 0.0f;        // ticks
    std::size_t level = 0;    // the gun's when it left, from 0
    int ticks = 0;            // since then
    std::array<Vec, 4> trail; // where its tail was, the last first

    Vec tail() const { return at - way * 0.4f; }
};

struct Mine {
    std::uint32_t id = 0;
    Vec at, velocity;         // units a second
    std::array<Vec, 3> axes;  // the way it lies
    Vec spin_axis;
    float spin = 0.0f;        // radians a tick
    float life = 0.0f, arm = 0.0f;  // ticks
    float quiet = 0.0f;       // ticks until its next bounce is heard
    bool heavy = false;
    std::size_t level = 0;
};

struct Seeker {
    std::uint32_t id = 0;
    Vec at, velocity;         // units a second
    Vec front, side, up;      // unit vectors
    float speed = 0.0f, most = 0.0f, faster = 0.0f;  // units a second, and more each tick
    float life = 0.0f, age = 0.0f;                   // ticks
    Target target;
    bool looks = true;        // until it has looked in vain
    float weave = 0.0f, weave_rate = 0.0f;           // radians, and degrees a tick
    float wander_a = 0.0f, wander_b = 0.0f;          // radians
    float turn = 0.0f;                               // radians a tick
    float trail_wait = 0.0f;
    std::array<Vec, 4> trail;
    std::size_t level = 0;

    Vec tail() const { return at - front * 0.3f; }
};

// Something close by that can be hurt.
struct Near {
    Target target;
    Vec place, aim;
    bool enemy = false;
    bool drawn = false;
};

// What the shots meet and do. The game answers, so tests can stand in for it.
class Field : public World {
public:
    // The enemies alive and the breakables within `reach` of `centre`, by their bounding spheres, the nearest first.
    virtual std::vector<Near> near(Vec centre, float reach) = 0;
    // Where to aim at `target`. False once it is dead or gone.
    virtual bool follow(Target target, Vec& aim) = 0;
    virtual Swept sweep(const Sweep& sweep) = 0;
    // `push` is the shove, of any length.
    virtual void hit(int slot, std::uint32_t mask, float damage, Vec from, Vec push) = 0;

    // For its looks and sounds, after each has moved.
    virtual void flew(const Rocket& rocket) = 0;
    virtual void burst(const Rocket& rocket, const Contact& contact) = 0;
    virtual void bounced(const Mine& mine) = 0;
    virtual void burst(const Mine& mine) = 0;
    virtual void flew(const Seeker& seeker, float travelled) = 0;
    virtual void burst(const Seeker& seeker) = 0;
};

class Shots {
public:
    // `ticks` is how many of 60 a second go into one of the game's.
    explicit Shots(float ticks, std::uint32_t seed = 17) : m_ticks(ticks), m_random(seed) {}

    void use(const Balance& balance) { m_balance = &balance; }

    void fire(std::size_t level, Vec from, Vec way);
    // One game tick, `eye` being where the camera is.
    void tick(Vec hero, Vec eye, Field& field);
    void clear();

    const std::vector<Rocket>& rockets() const { return m_rockets; }
    const std::vector<Mine>& mines() const { return m_mines; }
    const std::vector<Seeker>& seekers() const { return m_seekers; }

    static constexpr float kSpeed = 60.0f;  // units a second (the weapon table)
    static constexpr float kMineDamage = 0.1f, kSeekerDamage = 0.2f;  // of a rocket's
    // RAC2-adjusted: no more than this at once, as each is one of the 256 props all mods share.
    static constexpr std::size_t kMostMines = 40, kMostSeekers = 40;

    void throw_mine(std::size_t level, Vec at, Vec velocity, int index);
    void send_seeker(std::size_t level, Vec at, Vec velocity, float speed, float most, float faster);

private:
    struct Claim {
        Target target;
        float left;  // ticks
    };
    bool fly(Rocket& r, Vec hero, Field& field, Contact& contact);
    void end(const Rocket& r, const Contact& contact, Vec eye, Field& field);
    bool roll(Mine& m, Field& field);     // false when it is over
    bool chase(Seeker& s, Field& field);  // false when it is over
    void look_for_target(Seeker& s, Field& field);
    void steer(Seeker& s, Vec aim);

    float m_ticks;
    Random m_random;
    const Balance* m_balance = nullptr;
    std::vector<Rocket> m_rockets;
    std::vector<Mine> m_mines;
    std::vector<Seeker> m_seekers;
    std::vector<Claim> m_claims;
    std::uint32_t m_next = 1;
};

}  // namespace rac3::annihilator
