// SPDX-License-Identifier: GPL-3.0-or-later
// How the ray, the ducks and their eggs look, apart from their models: qwack_beam_draw, qwack_beam_update's sparks, and what
// the ducks' own updates throw off (src/levels/shared/gameplay in rac3-decomp). No engine calls here.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

#include "shared/blast.hpp"
#include "shared/quad_art.hpp"
#include "shared/random.hpp"
#include "weapons/qwack_o_ray/flock.hpp"
#include "weapons/qwack_o_ray/pace.hpp"
#include "weapons/qwack_o_ray/parts.hpp"
#include "weapons/qwack_o_ray/pictures.hpp"
#include "weapons/qwack_o_ray/ray.hpp"

namespace rac3::qwack_o_ray {

// Never more quads than this in one picture of the game. What is left out are the oldest particles.
constexpr std::size_t kMostQuads = 1200;

// One that swings as it falls. It is a model of its own.
struct Feather {
    std::uint32_t id = 0;
    Vec at, velocity;  // units a tick
    Vec x, y, z;       // the way it is turned: unit vectors
    float opacity = 1.0f;
    float heading = 0.0f, phase = 0.0f, swings = 0.0f, falls = 0.0f;
    int life = 0;      // ticks
};

class Looks : public QuadArt<Art> {
public:
    // The level below a place, at most this far down, and the way out of it.
    using Ground = std::function<bool(Vec from, float down, Vec& at, Vec& normal)>;

    explicit Looks(Pace pace, std::uint32_t seed = 37) : QuadArt(kMostQuads), m_pace(pace), m_random(seed) {}

    void clear();
    // At the start of a tick, before the others.
    void start(const Eye& eye);
    // `target` is the place of the enemy it is on, null for none.
    void ray(const Ray& ray, Vec muzzle, Vec barrel, const Vec* target, bool strong);
    void flock(const Flock& flock, const Points& points, std::size_t level, const Ground& ground, Blasts& blasts);
    // At its end: what there is to draw.
    void finish();

    const std::vector<Feather>& feathers() const { return m_feathers; }

private:
    // A spark that swirls around the enemy the ray is on.
    struct Homing {
        Vec at, velocity;
        std::uint32_t colour = 0;
        float size = 0.0f;
        int life = 0, age = 0;
        float angle = 0.0f;
    };
    struct Star {
        std::uint32_t duck;
        Vec off;
        float turn, phase, spins;
    };

    float any_angle() { return m_random.between(-kPi, kPi); }
    Vec jitter(float by);
    Mote mote(Vec at, Vec velocity, Art art, std::uint32_t colour, int life, float opacity, float size, float size_end);
    void tube(const Ray& ray, bool strong);
    void spiral(const std::array<Vec, kRayPoints>& points, std::uint32_t colour);
    void pulses(const Ray& ray, bool strong);
    void sparks(const Ray& ray, Vec muzzle, Vec barrel, const Vec* target, bool strong);
    void burns(Vec at);
    void shadow(Vec at, float half, const Ground& ground);
    void blitzer(const Duck& d, const Points& points);
    void duck_ends(const FlockEvent& e, Blasts& blasts);
    void fall(Feather& f);

    Pace m_pace;
    Random m_random;
    std::uint32_t m_next = 1;
    float m_ribbon_scroll = 0.0f, m_length_scroll = 0.0f, m_first_scroll = 0.0f, m_second_scroll = 0.0f;
    std::vector<Homing> m_homing;
    std::vector<Star> m_stars;
    std::vector<Feather> m_feathers;
};

}  // namespace rac3::qwack_o_ray
