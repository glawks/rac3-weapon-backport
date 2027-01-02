// SPDX-License-Identifier: GPL-3.0-or-later
// How its shots look: shock_blaster_muzzle, shock_blaster_shot_draw, shock_blaster_ray_update with its ribbon and end,
// shock_blaster_charge_rings, the same of the cannon, shock_cannon_beam_draw, shock_cannon_domes_draw, shock_arc_draw and
// the gun's lamps. RAC2's own particles have other pictures than RAC3's, so most are drawn here. No engine calls here.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/particles.hpp"
#include "shared/quad_art.hpp"
#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "weapons/shock_blaster/blaster.hpp"
#include "weapons/shock_blaster/pictures.hpp"

namespace rac3::shock_blaster {

// Never more quads than this in one picture of the game: the other weapons' busiest has 950. What is left out are
// flames.
constexpr std::size_t kMostQuads = 800;

class Looks : public QuadArt<Art> {
public:
    explicit Looks(bool pal, std::uint32_t seed = 3) : QuadArt(kMostQuads), m_pal(pal), m_random(seed) {}

    void clear();
    // One tick, after the blaster's. `in_hand` is whether the gun is, and `level` is from 0.
    void tick(const Blaster& blaster, bool in_hand, std::size_t level, const Eye& eye, Particles& particles);
    // How bright the screen is lit, 0 to 1.
    float flash() const { return m_flash; }

private:
    struct Tracer {
        Vec tail, end, velocity;
        float off;             // degrees from the middle of the shot
        int life, left;
        bool big;
        float scroll = 0.0f;
    };
    struct Spoke {
        Vec at, velocity;
        int ticks;
    };
    int ticks(int of_60) const { return m_pal ? (of_60 * 5 + 2) / 6 : of_60; }
    float speed(float a_tick) const { return m_pal ? a_tick * 1.2f : a_tick; }
    float gravity(float a_tick) const { return m_pal ? a_tick * 1.44f : a_tick; }
    float any_angle() { return m_random.between(-3.1415927f, 3.1415927f); }
    Art any_bolt() { return static_cast<Art>(static_cast<int>(Art::Bolt1) + m_random.whole(0, 3)); }

    void sparkle(Vec at, std::uint32_t colour, float opacity, int life, float size, float size_end, Art art);
    void charge(const Blaster& b);
    void burst(const Blaster& b, Particles& particles);
    void trace(const Blaster& b, Particles& particles);
    void tracers();
    void shot(const Blaster& b, Particles& particles);
    void rings(const Blaster& b);
    void beam(const Blaster& b);
    void lamps(const Blaster& b, std::size_t level);
    void spokes();

    void fan(Vec middle, Vec x, Vec y, Vec z, Art art, std::uint32_t colour, int strength, int rings, float scroll);

    bool m_pal;
    Random m_random;
    std::vector<Tracer> m_tracers;
    std::vector<Spoke> m_spokes;
    Vec m_at, m_aim;           // of the last shot
    float m_burst_angle = 0.0f, m_turn_a = 0.0f, m_turn_b = 0.0f;
    float m_scroll = 0.0f, m_scrolls[3] = {};
    float m_beam_scroll[2] = {};
    float m_flash = 0.0f;
};

}  // namespace rac3::shock_blaster
