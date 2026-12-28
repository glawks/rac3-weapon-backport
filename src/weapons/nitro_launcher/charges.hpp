// SPDX-License-Identifier: GPL-3.0-or-later
// What the Nitro Launcher throws and what comes of it: the charges, their blasts with the acid cloud, and the
// small shots of the Nitro Eruptor's. After nitro_charge_update, nitro_blast_update, nitro_acid_cloud_update,
// eruptor_blast_update and enemy_bullet_update, NTSC-U's (func_L01_00361218, func_L01_0035E718,
// func_L01_0039B6B8 and func_L01_0038A7B8 in rac3-decomp's src/us). No engine calls here.
//
// Everything is counted in RAC3's steps of a sixtieth of a second, with its NTSC-U numbers. A game tick makes
// one, and on PAL six in five ticks.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"
#include "weapons/nitro_launcher/balance.hpp"

namespace rac3::nitro_launcher {

struct Charge {
    std::uint32_t id = 0;       // nothing else here has the same
    Vec at, velocity;           // units a step
    Vec x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1};  // the way it lies
    float roll = 0.0f, tilt = 0.0f, heading = 0.0f;
    int left = 50;              // steps until it goes off over any ground
    int fuse = 0;               // steps left since it hit something, 0 for none yet
    bool spent = false;         // it goes off at the next step
    std::size_t level = 0;      // the gun's when it left, from 0
};

struct Blast {
    enum class Phase { Gathers, Flashes, Burns };
    std::uint32_t id = 0;
    Vec at, ground;             // `ground`: what is below it, or 20 down
    Vec velocity;               // the charge's
    std::size_t level = 0;
    Phase phase = Phase::Gathers;
    int left = 0;               // steps of the first two phases
    int burns = 0;              // steps left of the last one
    // For its looks.
    float scale = 0.0f, pull = 0.0f;
    float bands = 0.0f, ring = 1.0f, shrink = 1.0f, lens_turn = 0.0f;
    int ring_opacity = 0;
    int intro = 0;              // steps of the Eruptor's dome of light
    float intro_wide = 1.0f, intro_high = 1.0f;
    std::vector<Target> hurt;   // each is hurt once

    bool last() const { return level + 1 == kLevels; }
    // How far it reaches at this step.
    float reach() const;
};

struct Cloud {
    std::uint32_t id = 0;
    Vec at;
    std::size_t level = 0;
    int left = 30;              // steps
    std::vector<Target> hurt;
};

struct Fragment {
    std::uint32_t id = 0;
    Vec at, before, velocity;   // units a step
    float flown = 0.0f, spin = 0.0f;
    int left = 181;
};

// Something close by that can be hurt.
struct Near {
    Target target;
    Vec place, aim;
    bool enemy = false;
};

// What they meet and do. The game answers, so tests can stand in for it.
class Field : public World {
public:
    // The enemies alive and the breakables within `reach` of `centre`, by their bounding spheres, the nearest first.
    virtual std::vector<Near> near(Vec centre, float reach) = 0;
    virtual bool breakable(int slot) = 0;
    // `push` is the shove, of any length.
    virtual void hit(int slot, std::uint32_t mask, float damage, Vec from, Vec push) = 0;

    // For their looks and sounds.
    virtual void went_off(const Blast& blast) = 0;                  // a charge has turned into it
    virtual void flashed(const Blast& blast) = 0;                   // each step of its flash
    virtual void burst(const Blast& blast) = 0;                     // the step it breaks out
    virtual void burned(const Blast& blast) = 0;                    // each step it hurts in
    virtual void struck(const Cloud& cloud, Vec to) = 0;            // a bolt out of the cloud
    virtual void flew(const Fragment& fragment) = 0;
    virtual void burst(const Fragment& fragment) = 0;
};

class Charges {
public:
    explicit Charges(std::uint32_t seed = 23) : m_random(seed) {}

    void use(const Balance& balance) { m_balance = &balance; }

    void throw_one(std::size_t level, Vec from, Vec velocity);
    // One step.
    void step(Vec hero, Field& field);
    void clear();

    const std::vector<Charge>& charges() const { return m_charges; }
    const std::vector<Blast>& blasts() const { return m_blasts; }
    const std::vector<Cloud>& clouds() const { return m_clouds; }
    const std::vector<Fragment>& fragments() const { return m_fragments; }

    static constexpr float kGravity = 12.0f / 3600.0f;     // units a step a step
    static constexpr float kAcid = 0.001f;                 // of the blast's damage
    // The reach of the cloud, from V2.
    static float cloud_radius(std::size_t level) { return level == 1 ? 3.5f : level == 2 ? 3.75f : 4.0f; }

private:
    void move(Charge& c, Field& field);
    void go_off(const Charge& c, Field& field);
    void move(Blast& b, Field& field);
    void break_out(Blast& b, Field& field);
    void move(Cloud& c, Field& field);
    bool move(Fragment& f, Vec hero, Field& field);
    void hurt_around(Blast& b, Field& field);

    std::uint32_t next_id() { return ++m_last_id; }
    float any_angle() { return m_random.between(-3.1415927f, 3.1415927f); }

    const Balance* m_balance = nullptr;
    Random m_random;
    std::uint32_t m_last_id = 0;
    std::vector<Charge> m_charges;
    std::vector<Blast> m_blasts;
    std::vector<Cloud> m_clouds;
    std::vector<Fragment> m_fragments;
};

// RAC3's steps in the game's ticks.
class Steps {
public:
    explicit Steps(float each) : m_each(each) {}
    int next() {
        m_owed += m_each;
        const int whole = static_cast<int>(m_owed + 0.001f);
        m_owed -= static_cast<float>(whole);
        return whole;
    }
    // The part of a step that is still owed: what moves is drawn this much further on.
    float ahead() const { return m_owed > 0.001f ? m_owed : 0.0f; }

private:
    float m_each, m_owed = 0.0f;
};

}  // namespace rac3::nitro_launcher
