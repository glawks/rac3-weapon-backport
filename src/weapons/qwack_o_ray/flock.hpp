// SPDX-License-Identifier: GPL-3.0-or-later
// What becomes of enemies: V1 to V3's ducks, which stand about and lay eggs that blow up, V4's, which run at enemies and blow
// up themselves, and V5's one burning duck, which flies with the hero and attacks (qwack_duck_update, qwack_duck_egg_update,
// qwack_duck_v4_update, blitzer_duck_update and qwack_duck_v5_tick in rac3-decomp). No engine calls here.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"
#include "weapons/qwack_o_ray/balance.hpp"
#include "weapons/qwack_o_ray/field.hpp"
#include "weapons/qwack_o_ray/pace.hpp"

namespace rac3::qwack_o_ray {

constexpr std::size_t kMostDucks = 12, kMostEggs = 36;

enum class Kind { Plain, Runner, Blitzer };

struct Duck {
    enum class Doing { Stands, Flees, Wanders, Idles, Runs, Appears, Returns, Hovers, Attacks };

    std::uint32_t id = 0;
    Kind kind = Kind::Plain;
    Vec at;
    float heading = 0.0f, turning = 0.0f;
    float speed = 0.0f;       // units a tick
    Doing doing = Doing::Stands;
    int clip = 0;             // of its class's movements
    float moved = 0.0f;       // ticks of it gone by, at 60 a second
    float pace = 1.0f;        // and how fast it goes
    int life = 0, wait = 0;   // ticks: what it has left, and until it does something else
    int egg_wait = 0;
    int age = 0;
    Target target;
    Vec target_at;
    // The Blitzer's.
    int pecks = 0, quiet = 0;
    float bob = 0.0f, bobs = 0.0f;
};

struct Egg {
    std::uint32_t id = 0;
    Vec at, velocity;  // units a tick
    Vec x, y, z;       // the way it is turned: unit vectors
    Vec axis;
    float spin = 0.0f;
    int fuse = 0, arms = 0;  // ticks
};

struct FlockEvent {
    enum class Kind { Hatches, DuckEnds, EggBursts } kind;
    Vec at;
    rac3::qwack_o_ray::Kind duck = rac3::qwack_o_ray::Kind::Plain;
    std::size_t others = 0;  // the ducks that were out then: RAC3 makes that many fewer feathers
};

// Where the Blitzer flies beside the hero.
Vec place_beside(const Master& master);

class Flock {
public:
    explicit Flock(Pace pace, std::uint32_t seed = 31) : m_pace(pace), m_random(seed) {}

    // An enemy that stood at `at` turns into one.
    void hatch(Vec at, std::size_t level, Field& field);
    // One tick. `level` is the gun's now, as all ducks have it in RAC3.
    void step(std::size_t level, const Balance& balance, const Master& master, Field& field);
    void clear();

    const std::vector<Duck>& ducks() const { return m_ducks; }
    const std::vector<Egg>& eggs() const { return m_eggs; }
    const std::vector<FlockEvent>& events() const { return m_events; }  // since forget_events()
    // Once they are shown.
    void forget_events() { m_events.clear(); }

private:
    using Doing = Duck::Doing;

    void move(Duck& d, int clip, float pace = 1.0f);
    // True as its movement ends or starts over.
    bool advance(Duck& d) const;
    void turn(Duck& d, float goal, float gain, float most) const;
    // A step along the ground. False when something is in its way.
    bool walk(Duck& d, float far, Field& field) const;
    bool grounded(Duck& d, Field& field) const;
    void lay(Duck& d, float high);
    void end(const Duck& d, std::size_t level, const Balance& balance, Field& field);
    // The best enemy for a duck at `from` by RAC3's own rule, which likes those to one side of the level better.
    const Foe* search(Vec from, float likes, float range, Field& field) const;

    // False when it is over.
    bool plain(Duck& d, std::size_t level, const Master& master, Field& field);
    bool runner(Duck& d, const Master& master, Field& field);
    bool blitzer(Duck& d, std::size_t level, const Balance& balance, const Master& master, Field& field);
    bool step(Egg& e, std::size_t level, const Balance& balance, Field& field);

    Pace m_pace;
    Random m_random;
    std::uint32_t m_next = 1;
    std::vector<Duck> m_ducks;
    std::vector<Egg> m_eggs;
    std::vector<FlockEvent> m_events;
};

}  // namespace rac3::qwack_o_ray
