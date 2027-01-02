// SPDX-License-Identifier: GPL-3.0-or-later
// How its shots look: n60_bullet_draw with its tracer and its trail of embers, n60_bullet_glance, the muzzles of both
// guns, n90_bullet_tail_draw, n90_bullet_impact, n90_bullet_fizzle and the gun's lamp. RAC2's own particles have other
// pictures than RAC3's, so most are drawn here. No engine calls here.
#pragma once

#include <cstddef>
#include <cstdint>

#include "shared/blast.hpp"
#include "shared/particles.hpp"
#include "shared/quad_art.hpp"
#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "weapons/n60_storm/pictures.hpp"
#include "weapons/n60_storm/storm.hpp"

namespace rac3::n60_storm {

// Never more quads than this in one picture of the game: the other weapons' busiest has 950. What is left out are the
// oldest embers.
constexpr std::size_t kMostQuads = 800;

class Looks : public QuadArt<Art> {
public:
    explicit Looks(bool pal, std::uint32_t seed = 5) : QuadArt(kMostQuads), m_pal(pal), m_random(seed) {}

    void clear();
    // One tick, after the storm's. `lamp` is the glow of the gun in hand, 0xBBGGRR, or 0 for none.
    void tick(const Storm& storm, std::uint32_t lamp, const Eye& eye, Particles& particles, Blasts& blasts);

private:
    int ticks(int of_60) const { return m_pal ? (of_60 * 5 + 2) / 6 : of_60; }
    float a_tick(float a_second) const { return a_second / (m_pal ? 50.0f : 60.0f); }
    float gravity(float a_tick) const { return m_pal ? a_tick * 1.44f : a_tick; }
    float any_angle() { return m_random.between(-kPi, kPi); }
    Vec off(float most) {
        const float x = m_random.either_way(0.0f, most), y = m_random.either_way(0.0f, most);
        return {x, y, m_random.either_way(0.0f, most)};
    }

    void muzzle(const Storm& storm);
    void bullet(const Bullet& b);
    void trail(const Bullet& b);
    void last_bullet(const Bullet& b, const Timing& times);
    void tail(const Bullet& b, const Timing& times);
    void event(const Event& e, Particles& particles, Blasts& blasts);
    void embers(Vec at, int count, Particles& particles);
    void glares(Vec at, int count, float slow, float fast, float scatter, bool rises, Particles& particles);
    void bursts(Vec at, bool smoke);

    bool m_pal;
    Random m_random;
    float m_scroll = 0.0f;
};

}  // namespace rac3::n60_storm
