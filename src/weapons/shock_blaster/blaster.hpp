// SPDX-License-Identifier: GPL-3.0-or-later
// How the Shock Blaster fires: shock_blaster_update with shock_blaster_ray, and for V5 shock_cannon_update
// (NTSC-U func_L01_0036A860 and its neighbours in rac3-decomp), and what the shock mod does at V4 and V5
// (shock_mod_tick, shock_arcs_update). No engine calls here, so tests can run it.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/damage.hpp"
#include "shared/random.hpp"
#include "shared/targeting.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"
#include "weapons/shock_blaster/balance.hpp"
#include "weapons/shock_blaster/gun.hpp"

namespace rac3::shock_blaster {

// The ticks that differ between the discs, which both games count in their own frames.
struct Timing {
    int charge;         // of holding until it is charged
    int cooldown;       // V1's, from its hit
    int pose_delay;     // from the trigger to the flash, with the gun up
    int recover;        // from the hit to the next shot
    int pump;           // from the hit to the noise of it, V1 to V4
    int aim_wait;       // in first person, before the first shot
    int beam;           // of V5's beam
    int beam_grows;     // as many ticks are left when its light starts to shrink
    int rings;          // of the rings of light at a shot
    int rings_grow;
    int flash, glow;    // of the shot's looks: the rings along it, and the glow at the muzzle
    int forgets;        // ticks without a hit, after which the gun hurts the same one again
};
constexpr Timing timing(bool pal) {
    return pal ? Timing{66, 25, 4, 17, 42, 33, 25, 13, 17, 13, 7, 2, 7} : Timing{79, 30, 5, 20, 50, 40, 30, 16, 20, 16, 8, 3, 9};
}
constexpr int kDelay = 2;             // from the trigger to the flash otherwise
constexpr int kGrace = 20;            // ticks a press waits for the gun to be ready, V2 to V4
constexpr int kSpokeTicks = 2;
constexpr int kBeamRounds = 10;
constexpr float kBeamDamage = 10.0f, kChargedDamage = 3.0f;
constexpr float kReach = 32.0f, kBeamReach = 40.0f;  // units
constexpr int kRays = 20, kCannonRays = 23;          // and three more at fixed places
constexpr float kShockReach = 8.0f, kShockDamage = 0.25f;
constexpr int kShockTicks = 10, kShockStays = 30;
constexpr std::size_t kMostArcs = 48;
constexpr float kDegree = 0.017453292f;

// How he holds the gun this tick. Directions are unit vectors.
struct Stance {
    Vec muzzle;             // where its shots start
    Vec tip;                // where V5's beam is seen to start
    Vec gun;                // the gun's own place
    Vec x, y, z;            // and its axes: the barrel points along -y
    Vec aim, up, ahead;     // where it shoots, his up, and the way his body faces
    Vec hero, moves;        // his place, and how far he goes in a tick
    Vec eye;
    bool first_person = false;
};

struct Trigger {
    bool held = false, pressed = false;
    bool may_fire = false;
    bool raised = false;    // he is still in the pose of the last shot, or the gun is up anyway
    int ammo = 0;
    std::size_t level = 0;  // from 0
};

// The game's side of it.
class Field {
public:
    virtual ~Field() = default;
    // The first thing between two places.
    virtual bool shot(Vec from, Vec to, Contact& contact) = 0;
    // What can be hurt, and the identity of the one in a slot.
    virtual std::vector<Body> bodies() = 0;
    virtual std::uint32_t identity(int slot) = 0;
    // The live enemies in the picture.
    virtual std::vector<Candidate> enemies() = 0;
    // Where to aim at one. False once it is gone.
    virtual bool aim(Target target, Vec& at) = 0;
    // Shots go through it until solid(), which comes in the same tick.
    virtual void let_through(int slot) = 0;
    virtual void solid() = 0;
    virtual void hurt(const Body& victim, float damage, Vec from, Vec push) = 0;
    // Takes a round. False when it cannot.
    virtual bool spend() = 0;
    virtual void noise(Noise noise) = 0;
};

// One pellet of a shot, for its looks.
struct Ray {
    Vec from, to;
    float off = 0.0f;       // degrees from the middle of the shot
};

// What a shot shows at the muzzle, in the tick of its flash.
struct Flash {
    bool any = false;
    Vec at, aim, gun;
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

class Blaster {
public:
    explicit Blaster(bool pal, std::uint32_t seed = 1) : m_time(timing(pal)), m_random(seed), m_wait(timing(pal).aim_wait) {}

    // Each tick in hand.
    void tick(const Trigger& trigger, const Stance& stance, const Balance& balance, Field& field);
    // Each tick after that, in hand or not: the lightning, and the hits of this tick.
    void step(Field& field);
    // After its looks: what happened in this tick is over.
    void done();
    void put_away();
    void clear();

    const Stance& stance() const { return m_stance; }
    bool cannon() const { return m_cannon; }          // it is V5's gun
    bool fired() const { return m_fired; }            // in this tick
    bool busy() const { return m_state != State::Ready || m_beam > 0; }
    int charge() const { return m_charge; }
    bool charging() const { return m_charging; }      // the button is held, from V2 on
    bool charged() const { return m_charging && m_charge >= m_time.charge; }

    const Flash& flash() const { return m_flash; }
    const std::vector<Ray>& rays() const { return m_rays; }  // of this tick
    bool big() const { return m_big; }                // the last shot was charged, or V5's
    // Ticks left: of the spokes, of the rings along the shot and of the glow, which start with the flash, and of the
    // rings of light and the beam, which start as he fires.
    int spokes() const { return m_delay == 0 ? m_spokes : 0; }
    int trail() const { return m_delay == 0 ? m_trail : 0; }
    int glow() const { return m_delay == 0 ? m_glow : 0; }
    int rings() const { return m_rings; }
    int beam() const { return m_beam; }
    bool stocked() const { return m_was_charged; }    // the last shot was a charged one
    const Timing& times() const { return m_time; }

    const std::vector<Arc>& arcs() const { return m_arcs; }

private:
    enum class State { Ready, Fires, Hits, Recovers };
    struct Hurt {
        Target who;
        int ticks = 0;     // since the last hit
    };
    struct Hit {
        Body victim;
        float damage;
        Vec from, push;
    };

    bool pull(const Trigger& t, Field& field);
    void fire(const Trigger& t, Field& field);
    void strike(std::size_t level, float damage, Field& field);
    void shoot_ray(Vec way, float off, float damage, bool shocks, std::vector<Target>& shocked, Field& field);
    void beam(float damage);
    void shock(const Body& victim, float damage, std::vector<Target>& shocked, Field& field);
    void add_arc(Target source, Target target, Vec from_off, Vec to_off, bool hurts, int reach, int stays, float damage, Field& field);
    void hurt(const Body& victim, float damage, Vec from, Vec push);
    Vec any_way(float length);

    Timing m_time;
    Random m_random;
    Stance m_stance;
    State m_state = State::Ready;
    std::vector<Body> m_bodies;  // in this tick
    int m_wait;  // in first person, until he may fire
    int m_charge = 0, m_cooldown = 0, m_delay = 0, m_recover = 0, m_pump = 0;
    bool m_charging = false, m_charged = false, m_cannon = false, m_fired = false, m_big = false, m_clicks = false, m_was_charged = false;
    int m_spokes = 0, m_trail = 0, m_glow = 0, m_rings = 0, m_beam = 0;
    Flash m_flash;
    std::vector<Ray> m_rays;
    std::vector<Arc> m_arcs;
    std::vector<Hurt> m_hurt;
    std::vector<Hit> m_hits;
};

}  // namespace rac3::shock_blaster
