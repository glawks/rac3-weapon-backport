// SPDX-License-Identifier: GPL-3.0-or-later
// How the Nitro Launcher's blasts look: nitro_blast_implosion_draw, nitro_blast_bands_draw, nitro_blast_dome_draw and
// nitro_blast_ring_strip, the acid cloud with its arcs, eruptor_draw_dome, eruptor_draw_gather, eruptor_draw_grow and
// eruptor_draw_rings, the small shots, three kinds of ray and the mark where a charge would land (rac3-decomp's
// eruptor_blast_update.c, nitro_blast_update.c, comet_end_fx.c and particle_update_fire_smoke.c, with NTSC-U's
// numbers). It makes a list of quads for each picture. No engine calls here.
//
// RAC3 cuts its rings, discs and lens out with a mask in the picture's own opacity, which OpenRAC's
// renderer keeps none of. Here they are made of small pieces, each corner as see-through as the mask is there.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/effect_picture.hpp"
#include "shared/quads.hpp"
#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "weapons/nitro_launcher/charges.hpp"
#include "weapons/nitro_launcher/pictures.hpp"

namespace rac3::nitro_launcher {

// Where it is all seen from, and the hero, whom some of it is turned to.
struct Eye {
    Vec at, forward, up;
    Vec level_up = {0.0f, 0.0f, 1.0f};
    Vec hero, hero_forward = {1.0f, 0.0f, 0.0f};
};

class Looks {
public:
    explicit Looks(std::uint32_t seed = 37) : m_random(seed) {
        for (float& a : m_bands) a = any_angle();
    }

    // All of Art. Returns them as they are to be drawn with, and the shadow's.
    const std::vector<EffectPicture>& use(std::vector<EffectPicture> pictures);

    // ---- what happens in a step ----
    void burst(const Blast& blast, Vec eye);
    void burned(const Blast& blast);
    void struck(const Cloud& cloud, Vec to);
    // After all of a step's.
    void step();

    // ---- a tick's picture ----
    void begin(const Eye& eye, OnScreen on_screen);
    // `ahead`: the part of a step since the last one.
    void draw(const Charges& charges, float ahead);
    void landing(Vec at, Vec normal);
    // blob_shadow_add: the shadow of a charge at `at` on the ground below it.
    void shadow(Vec at, Vec ground, Vec normal);
    const Quads& quads() const { return m_quads; }

    void clear();
    std::size_t lines() const { return m_lines.size(); }
    std::size_t arcs() const { return m_arcs.size(); }

private:
    // A ray that flies off, by its two ends.
    struct Line {
        enum class Kind { Slows, Streaks, Smokes };
        Kind kind = Kind::Slows;
        Vec head, tail, way;
        float speed = 0.0f;                         // units a step
        float width = 0.0f, tail_width = 1.0f;      // half of it at the head, and the tail's part of that
        float first = 1.0f, last = 1.0f;            // what the width is multiplied by at its start and end
        int life = 0, left = 0, fade = 0;           // steps
        std::uint32_t colour = 0, tail_colour = 0;
    };
    struct Arc {
        std::size_t level = 1;
        Vec start, to, tip;
        std::array<float, 6> angle{}, turn{};
        std::array<float, 2> size{};
        int age = 0;
    };

    void gather(const Blast& b, Vec at);
    void grow(const Blast& b, Vec at);
    void domes(const Blast& b);
    void light_dome(const Blast& b, Vec at);
    void fire_ring(const Blast& b);
    void bands(const Blast& b, Art art, std::uint32_t colour, float radius, float span, const std::array<float, 6>& turns);
    void cloud(const Cloud& c);
    void arc(const Arc& a);
    void fragment(const Fragment& f, float ahead);

    bool in_sight(Vec at, float reach) const;
    void sprite(Vec at, Art art, std::uint32_t colour, float half, float nearer, float angle, Quad::Blend blend = Quad::Blend::Add);
    void disc(Vec at, std::uint32_t colour, float radius, float roll, float angle, float nearer, Quad::Blend blend);
    void ring(Vec at, float size, float angle, float stretch);
    void lens(const Blast& b, Vec at);
    void add(const Quad& q);
    const EffectPicture& picture(Art art) const { return m_pictures[static_cast<std::size_t>(art)]; }
    float any_angle() { return m_random.between(-3.1415927f, 3.1415927f); }
    Vec any_way();

    Random m_random;
    std::vector<EffectPicture> m_pictures;
    std::vector<float> m_ring_steps, m_disc_steps, m_lens_steps;  // where the masks change, 0 to 1
    Eye m_eye;
    OnScreen m_on_screen;
    Quads m_quads;
    std::vector<Line> m_lines;
    std::vector<Arc> m_arcs;
    // The angles, which all blasts share as in RAC3.
    std::array<float, 6> m_spin{}, m_bands{};
    int m_steps = 0;            // since the start, for the mark
    float m_scroll = 0.0f;
};

}  // namespace rac3::nitro_launcher
