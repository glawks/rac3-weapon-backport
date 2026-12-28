// SPDX-License-Identifier: GPL-3.0-or-later
// How the Spitting Hydra charges, takes hold of its targets, spits and strikes: hydra_update, hydra_arc_ends_set,
// hydra_arc_points_update, hydra_spit_strike and what hydra_arc_strip_draw hurts (NTSC-U func_L01_0031FB90,
// func_L01_00321580 and func_L01_003220F8, PAL func_L01_00320088 to func_L01_00322398). V5 is the Tempest.
//
// It counts in ticks of the game. RAC3 has the same counts on both discs, so on PAL all takes a fifth longer.
// No engine calls here, so tests can run it.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/damage.hpp"
#include "shared/lightning.hpp"
#include "shared/particles.hpp"
#include "shared/random.hpp"
#include "shared/targeting.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"
#include "weapons/spitting_hydra/balance.hpp"
#include "weapons/spitting_hydra/gun.hpp"

namespace rac3::spitting_hydra {

constexpr int kReady = 20;       // the ticks of charging before it can fire
constexpr int kFullCharge = 150;
constexpr std::size_t kMostArcs = 7;
constexpr std::array<std::size_t, kLevels> kArcs = {3, 4, 5, 6, 7};       // and as many targets
constexpr std::array<int, kLevels> kFireTicks = {30, 30, 35, 35, 40};     // of one shot, with no charging meanwhile
constexpr std::array<int, kLevels> kTakeEvery = {15, 15, 12, 12, 10};     // ticks from one target to the next

// The cones it looks for its targets in, and for the one its bolt goes to.
constexpr float kDegree = 0.017453292f;
constexpr Cone kHoldCone = {32.0f, 20.0f * kDegree, 20.0f * kDegree};
constexpr std::size_t kMostSeen = 8;
constexpr Cone kBoltCone = {10.0f, 35.0f * kDegree, 20.0f * kDegree, false, 45.0f * kDegree, 55.0f * kDegree};

constexpr std::uint32_t kBoltColour = 0x804020;  // blue, 0xBBGGRR

// How he holds the gun this tick. Directions are unit vectors.
struct Stance {
    Vec muzzle, gun;   // where it fires from, and the gun's own place
    Vec body;          // the gun's second point, where the arcs of its charge start
    Vec aim, up;       // the way his body faces, or in first person the camera
    Vec hero;
    Vec eye;           // the camera's place
    bool first_person = false;
};

struct Trigger {
    bool held = false, pressed = false;
    bool may_fire = false;
    int ammo = 0;
    std::size_t level = 0;  // from 0
};

// The game's side of it.
class Field {
public:
    virtual ~Field() = default;
    // The enemies in kHoldCone, the best first, at most kMostSeen.
    virtual std::vector<Candidate> ahead(Vec from, Vec aim) = 0;
    // The best enemy or crate in kBoltCone. False for none.
    virtual bool near(Vec from, Vec aim, Candidate& found) = 0;
    // Where to aim at a target it holds. False once it is dead, gone, hidden or out of the picture.
    virtual bool holds(Target target, Vec& aim) = 0;
    // The same for the bolt, which follows its target out of the picture too.
    virtual bool aim(Target target, Vec& at) = 0;
    // The first thing between two places, and where the level alone is.
    virtual bool shot(Vec from, Vec to, Contact& contact) = 0;
    virtual bool wall(Vec from, Vec to, Vec& point) = 0;
    // What can be hurt, and the identity of the one in a slot.
    virtual std::vector<Body> bodies() = 0;
    virtual std::uint32_t identity(int slot) = 0;
    virtual void hurt(const Body& victim, float damage, Vec from, Vec way) = 0;
    // Takes a round. False when it cannot.
    virtual bool spend() = 0;
    virtual void noise(Noise noise) = 0;
};

// One arc of a shot.
struct Arc {
    static constexpr std::size_t kPoints = 16;
    Vec end, bow;               // where it goes, and what it bends towards
    Target target;
    int delay = 0;              // ticks until it is seen
    std::array<Vec, kPoints> points{};
    std::size_t shown = 0;      // how many of its pieces are, up to the first wall
};

// One of the short arcs that feel around for the level while V3 and later charge.
struct Feeler {
    static constexpr std::size_t kPoints = 10;
    Vec end;
    int wait = 0;               // ticks until it goes elsewhere
    std::array<Vec, kPoints> points{};
    std::size_t shown = 0;
    bool laid = false, touches = false;
    Vec at;                     // where it touches
};

struct Bolt : Lightning {
    Target target;
    bool last = false;          // V5's, whose hit is the lightning's own
    bool followed = true;       // it starts at the gun, while that is in his hand
};

class Storm {
public:
    static constexpr std::size_t kChargePoints = 20;

    Storm(bool pal, std::uint32_t seed = 1) : m_pal(pal), m_random(seed) {}

    // Each tick in hand.
    void tick(const Trigger& trigger, const Stance& stance, const Balance& balance, Field& field, Particles& particles);
    // Each tick, in hand or not, after tick(): the bolts, and who was hurt when. `level` is the gun's now, from
    // 0, and `hero` and `up` are where a bolt starts without it.
    void step(std::size_t level, Vec hero, Vec up, const Balance& balance, Field& field, Particles& particles);
    // The gun is out of his hand.
    void put_away();
    void clear();

    int charge() const { return m_charge; }
    bool charging() const { return m_charging; }
    bool firing() const { return m_firing; }
    bool fired() const { return m_fired; }        // in this tick
    // How strong the light at its muzzle is, up to 0.7. 0 for none.
    float glow() const { return m_glow; }
    int since_shot() const { return m_since; }    // ticks
    const Stance& stance() const { return m_stance; }
    bool last() const { return m_last; }          // it is V5's gun

    const std::vector<Vec>& marks() const { return m_marks; }  // on the targets it holds
    bool full() const { return m_full; }                       // it holds as many as it can
    std::size_t held() const { return m_targets.size(); }

    const std::vector<Arc>& arcs() const { return m_arcs; }
    const std::array<std::array<Vec, kChargePoints>, 2>& charge_arcs() const { return m_charge_arcs; }
    const std::array<Feeler, 2>& feelers() const { return m_feelers; }
    const std::vector<Bolt>& bolts() const { return m_bolts; }

private:
    struct Hurt {
        Target who;
        int ticks = 0;     // since the last hit
        bool bolt = false; // which was V5's bolt, another attacker
        bool counts = true;
    };

    void hold(std::size_t level, Field& field);
    void lay_charge(std::size_t level, const Balance& balance, Field& field);
    void take(std::size_t level, Field& field);
    bool fire(std::size_t level, Field& field);
    void send_bolt(std::size_t level, Field& field);
    void strike(std::size_t level, float damage, Field& field, Particles& particles);
    void lay_arcs();
    void show_arcs(std::size_t level, float damage, Field& field, Particles& particles);
    void ball(Vec at, float reach, float damage, Field& field);
    void hurt(const Body& victim, float damage, Vec from, Vec way, bool bolt, Field& field);
    void smoke(Vec around, Vec at, std::uint32_t colour, Particles& particles);
    void let_go();
    Vec jitter(float most) { return {m_random.between(-most, most), m_random.between(-most, most), m_random.between(-most, most)}; }

    bool m_pal;
    Random m_random;
    Stance m_stance;
    int m_charge = 0, m_timer = 0, m_since = 0;
    std::uint32_t m_ticks = 0;
    bool m_charging = false, m_firing = false, m_fired = false, m_full = false, m_last = false;
    float m_glow = 0.0f;
    std::vector<Target> m_targets;
    std::vector<Vec> m_marks;
    std::vector<Arc> m_arcs;
    std::array<std::array<Vec, kChargePoints>, 2> m_charge_arcs{};
    std::array<Feeler, 2> m_feelers{};
    std::vector<Bolt> m_bolts;
    std::vector<Hurt> m_hurt;
    bool m_in_hand = false;
};

// RAC3's vec_cubic: the point `t` along from `start` to `end`.
Vec cubic(Vec start, Vec end, Vec bow, Vec far, float t);

}  // namespace rac3::spitting_hydra
