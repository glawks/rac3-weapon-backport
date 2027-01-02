// SPDX-License-Identifier: GPL-3.0-or-later
// How its shots and the infected look: infector_throw_spray, infector_blob_particles, infector_blob_gas,
// infector_splash_gas, infecto_bomb_particles, infecto_burst_start_fx and the smoke of enemy_infection_update. No engine
// calls here.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

#include "shared/enemy_fades.hpp"
#include "shared/quad_art.hpp"
#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "weapons/infector/blobs.hpp"
#include "weapons/infector/pace.hpp"
#include "weapons/infector/pictures.hpp"

namespace rac3::infector {

// Never more quads than this in one picture of the game. What is left out are the oldest particles.
constexpr std::size_t kMostQuads = 900;

class Looks : public QuadArt<Art> {
public:
    // The ground below `from`, up to `down` units below it, and its normal.
    using Ground = std::function<bool(Vec from, float down, Vec& at, Vec& normal)>;

    explicit Looks(Pace pace, std::uint32_t seed = 5) : QuadArt(kMostQuads), m_pace(pace), m_random(seed) {}

    void clear();
    // At the start of a tick, before the others. `hero` is where he stands.
    void start(const Eye& eye, Vec hero);
    // A shot of V1 to V4: `forward` and `left` are the way he faces.
    void spray(std::size_t level, Vec muzzle, Vec direction, Vec forward, Vec left, Vec up, const Ground& ground);
    // While the gun is ready to fire.
    void idle(Vec muzzle, bool last);
    void landing(Vec at, Vec normal);
    void shots(const Blobs& blobs, const Ground& ground);
    // An infected enemy's limbs, or places on one without.
    void infected(const EnemyBody& body);
    // At its end: what there is to draw.
    void finish();

private:
    // particle_spawn_sprite, in its own numbers: ticks of 60 a second and 210000ths of a unit.
    struct Sprite {
        Art art;
        int life;
        int opacity;
        float size, size_end;
        float gravity = 0.0f;
        int spin = -1;
        int opacity_end = 0;
        std::uint32_t colour = 0x05A182;
    };
    struct Bubble {
        Vec at, velocity;
        int left = 0;
        float size = 0.0f, most = 0.0f, top = 0.0f;
        float sway = 0.0f, sway_speed = 0.0f, sways = 0.0f;
        bool adds = false;
    };
    struct Ring {
        Vec at;
        float half = 0.0f, growth = 1.0f, angle = 0.0f;
        int age = 0;
    };

    float any_angle() { return m_random.between(-kPi, kPi); }
    bool one_in(int n) { return m_random.whole(0, n - 1) == 0; }
    // rand_direction: any way, `least` to `most` long.
    Vec any_way(float least, float most);
    void sprite_mote(Vec at, Vec velocity, const Sprite& s);
    void green_spark(Vec at, Vec velocity, float gravity);
    void gas(Vec ground, std::uint32_t colour, std::uint32_t colour_end, float reach, float size_end_least, float size_end_most,
             int life_least, int life_most, bool adds, float size_most = 1.5f, float nearest = 0.0f);
    void bubble(Vec below, float wide, bool may_add);
    void ring(Vec at, float least, float most, float growth);
    void trail(const Blob& b, const Ground& ground);
    void shadow(const Blob& b, const Ground& ground);
    void end(const End& e);
    void big_burst(const Burst& b);
    void flat_square(Vec at, Vec normal, float half, float angle, Art art, std::uint32_t colour);

    Pace m_pace;
    Random m_random;
    Vec m_hero;
    int m_ticks = 0;
    std::vector<Bubble> m_bubbles;
    std::vector<Ring> m_rings;
};

}  // namespace rac3::infector
