// SPDX-License-Identifier: GPL-3.0-or-later
// How the Holo Shield Glove's effects look: RAC3's own draw calls for them, as quads (rac3-decomp's
// src/levels/shared/ui/holo_shield_fold.c and its neighbours). No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/blast.hpp"
#include "shared/quad_art.hpp"
#include "shared/random.hpp"
#include "weapons/holo_shield/pace.hpp"
#include "weapons/holo_shield/pictures.hpp"
#include "weapons/holo_shield/shields.hpp"

namespace rac3::holo_shield {

// Never more quads than this in one picture of the game. What is left out are the oldest particles.
constexpr std::size_t kMostQuads = 1200;

class Looks : public QuadArt<Art> {
public:
    explicit Looks(Pace pace, std::uint32_t seed = 23) : QuadArt(kMostQuads), m_pace(pace), m_random(seed) {}

    void clear();
    // At the start of a tick, before the others.
    void start(const Eye& eye);
    // After the shields' step. `hero` is his chest.
    void shields(const Shields& all, std::size_t level, Vec hero, Blasts& blasts);
    // At the glove's palm while a shield can be thrown.
    void glove(Vec at);
    // Where a shield would land. Red where it must not.
    void landing(Vec at, Vec normal, bool good);
    // At its end: what there is to draw.
    void finish();

    // How opaque a shield's body is, 0 to 1, and its colour.
    static float body(const Shield& s);
    static Vec body_colour(const Shield& s);

private:
    // The turning layers of one shield (+0x34 to +0x4C of its state).
    struct Turns {
        std::uint32_t id = 0;
        float flat1 = 0.0f, flat2 = 0.0f, flat3 = 0.0f;
        float wall1 = 0.0f, wall2 = 0.0f, wall3 = 0.0f;
        float hit_ring = 0.0f;
        float flight = 0.0f;
        bool here = true;
    };

    Turns& turns(const Shield& s);
    void flying(const Shield& s, Turns& t);
    void wall(const Shield& s, Turns& t, std::size_t level);
    void old_wall(const Shield& s, const Turns& t, float near_a, float near_b);
    void new_wall(const Shield& s, Turns& t, std::size_t level, float near_a, float near_b);
    void sparks(const Shield& s);
    void charge(const Shield& s, std::size_t level);
    void links(const Shield& s, std::size_t level, Vec hero);
    void pulse(const Pulse& p);
    void quad(const Shield& s, Art art, std::uint32_t colour, float half, float push, float roll, Quad::Blend blend = Quad::Blend::Add);
    void strip(const Shield& s, const WallKind& kind, std::uint32_t colour, float roll, float turn, float push);
    Mote& mote(Vec at, Vec velocity, Art art, std::uint32_t colour, int life, float opacity, float opacity_end, float size, float size_end);
    Vec flat_way(float speed);

    Pace m_pace;
    Random m_random;
    std::vector<Turns> m_turns;
    int m_ticks = 0;
    float m_glove = 0.0f;
};

}  // namespace rac3::holo_shield
