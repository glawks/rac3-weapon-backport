// SPDX-License-Identifier: GPL-3.0-or-later
// How the Rift Inducer's shots and black holes look: RAC3's rift_flight_draw (func_L01_003770A8) and its
// trail (func_L01_003773C0, NTSC-U func_L01_00376328), the open hole (func_L01_00376490, NTSC-U
// func_L01_003753F8), the closing one (func_L01_00376D08, NTSC-U func_L01_00375C70), the smoke in
// rift_update, and the flash at the muzzle (func_L01_00374630 and func_L01_00373F78, NTSC-U
// func_L01_00372F48). It makes a list of quads for each picture, and particles. No engine calls here.
//
// RAC3 cuts its rings, discs and lens out with a mask in the picture's own opacity, which OpenRAC's
// renderer keeps none of. Here they are made of small pieces, each corner as see-through as the mask is there.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

#include "shared/effect_picture.hpp"
#include "shared/particles.hpp"
#include "shared/quads.hpp"
#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"
#include "weapons/rift_inducer/pictures.hpp"
#include "weapons/rift_inducer/rifts.hpp"

namespace rac3::rift_inducer {

// Where it is all seen from.
struct Eye {
    Vec at, forward, up;
    Vec level_up = {0.0f, 0.0f, 1.0f};
};

class Looks {
public:
    Looks(const Pace& pace, Particles& particles, std::uint32_t seed = 3)
        : m_particles(particles), m_random(seed), m_second(pace.rate), m_slower(pace.rate > 55.0f ? 5.0f / 6.0f : 1.0f) {}

    // All of Art. `half` is half the side of the game's sprite of size 1. Returns them as they are to
    // be drawn with.
    const std::vector<EffectPicture>& use(std::vector<EffectPicture> pictures);

    // A new tick's picture. The rest goes between this and quads().
    void begin(const Eye& eye, OnScreen on_screen, float half);
    void draw(const std::vector<Rift>& rifts, World& world);
    void swallowed(Vec at);
    // At the muzzle, for the one tick a shot leaves in. `ahead` and `up` are the gun's own, and `aim` is his.
    void muzzle(Vec at, Vec ahead, Vec up, Vec aim);
    // V5's gun, `glow` being its brightness from 0 to 255.
    void gun_glow(Vec at, float glow);
    const Quads& quads() const { return m_quads; }

    void clear();

private:
    static constexpr std::size_t kRays = 24;

    // An open hole's own state.
    struct Hole {
        std::uint32_t id = 0;
        bool here = true;
        float grown = 0.0f;                   // of the lens
        float first = 2.25f, second = 2.25f;  // the radii of the two rings that shrink again and again
        float turn = 0.0f, lens_turn = 0.0f, along = 0.0f;
        float radius = 0.0f;                  // of the rays
        std::array<Vec, kRays> base, ray;
        std::array<float, kRays> step;
    };

    bool in_sight(Vec at) const;
    void flight(const Rift& r);
    void trail(const Rift& r);
    void open(Hole& h, Vec at, World& world);
    void closing(Hole& h, Vec at);
    void smoke(Vec at, World& world);
    void suck(Vec from, Vec at, bool cover);
    void lens(const Hole& h, Vec at);
    void ring(Vec at, float size, float angle, float stretch);
    void rays(Hole& h, Vec at, float grow, std::uint32_t inner, float width, float wider);
    void disc(Vec at, std::uint32_t colour, float roll, float angle, float nearer);
    void sprite(Vec at, Art art, std::uint32_t colour, float size, float nearer, float angle, Quad::Blend blend = Quad::Blend::Add);
    void beam(Vec from, Vec to, float width, float width_end, std::uint32_t colour, std::uint32_t colour_end, float along);
    void flame_at_muzzle(Vec at, Vec ahead);
    void add(const Quad& q);
    const EffectPicture& picture(Art art) const { return m_pictures[static_cast<std::size_t>(art)]; }
    float any_angle() { return m_random.between(-3.1415927f, 3.1415927f); }
    Vec any_way();

    Particles& m_particles;
    Random m_random;
    float m_second;  // ticks
    float m_slower;  // what RAC3 slows some turns down by on NTSC-U
    std::vector<EffectPicture> m_pictures;
    std::vector<float> m_ring_steps, m_disc_steps, m_lens_steps;  // where the masks change, 0 to 1
    Eye m_eye;
    OnScreen m_on_screen;
    float m_half = 1.0f;
    Quads m_quads;
    std::vector<Hole> m_holes;
    // The flight's angles, which all shots share as in RAC3.
    float m_roll_first = 0.0f, m_roll_second = 1.5707964f, m_roll_third = 3.1415927f;
    float m_turn_first = 0.0f, m_turn_second = 0.0f, m_turn_third = 0.0f;
    float m_trail_turn = 0.0f;
};

}  // namespace rac3::rift_inducer
