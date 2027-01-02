// SPDX-License-Identifier: GPL-3.0-or-later
// How the agents, what they shoot and how they end look: agent_glows_draw, agent_jets_emit, the sparkles of agent_update,
// agent_bullet_draw with its trail and tracer, small_missile_glow_draw, small_blast_spawn, the comet, and the Dread blast
// (dread_blast_draw and its flames). No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

#include "shared/blast.hpp"
#include "shared/comet_art.hpp"
#include "shared/vec.hpp"
#include "weapons/agents_of_doom/agents.hpp"
#include "weapons/agents_of_doom/pace.hpp"
#include "weapons/agents_of_doom/pictures.hpp"

namespace rac3::agents_of_doom {

// Never more quads than this in one picture of the game. What is left out are the oldest particles.
constexpr std::size_t kMostQuads = 900;

class Looks : public CometArt<Art> {
public:
    // The ground below `from`, up to `down` units below it, and its normal.
    using Ground = std::function<bool(Vec from, float down, Vec& at, Vec& normal)>;

    explicit Looks(Pace pace, std::uint32_t seed = 17)
        : CometArt(kMostQuads, {Art::Smoke, Art::Glow, Art::Spark}, pace.pal, seed), m_pace(pace) {}

    void clear();
    // At the start of a tick, before the others.
    void start(const Eye& eye);
    // After the agents' step: they, their pods and their shots.
    void agents(const Agents& agents, const Ground& ground, Blasts& blasts, Particles& particles);
    // Where a pod would land. Red where it must not.
    void landing(Vec at, Vec normal, bool good);
    // At its end: what there is to draw.
    void finish();

private:
    // FlameParticle: the Dread blast's fire, which goes dark.
    struct Flame {
        enum class Kind { Inside, OnBall, Circle } kind = Kind::Inside;
        Vec at, way;
        std::uint32_t to = 0;
        float size = 0.0f, size_end = 0.0f;
        float rises = 0.0f, speed = 0.0f;
        float angle = 0.0f, spin = 0.0f, spin_end = 0.0f, spin_now = 0.0f;
        float opacity = 0.0f;
        std::uint32_t colour = 0x103080;
        float size_now = 0.0f;
        int age = 0, life = 1;
        bool ends = false;
        std::size_t face = 0;  // of the ball, for those on it
    };
    struct Moved {
        std::uint32_t id;
        Vec at;
    };
    static constexpr std::size_t kAround = 12, kUpBall = 12, kBallFaces = kAround * kUpBall;

    void agent(const Agents& all, const Agent& a, const Ground& ground);
    void sparkle(Vec at, float least, float most, bool may_cover);
    void bullet(const Bullet& b);
    void rocket(const Rocket& r, Particles& particles);
    void ended(const ShotEvent& e, Blasts& blasts, Particles& particles);
    void small_blast(Vec at, float scale, Particles& particles);
    void wreckage(Vec at, Particles& particles);

    // The Dread blast.
    void dread(const Dread& d, int grows, int lasts, Particles& particles);
    void dread_ring(Vec at, float radius, float flat, std::uint32_t colour);
    void column(Vec at, float radius, std::uint32_t strength);
    void ball(Vec at, float radius, std::uint32_t strength, bool burns);
    void flame(Flame::Kind kind, Vec at, float around, std::size_t face = 0);
    void step_flames(bool dies);
    void draw_flames();

    void flat_square(Vec at, Vec normal, float half, float angle, Art art, std::uint32_t colour);
    void patch(const std::array<Quad::Corner, 4>& corners, Art art, Vec out);

    Pace m_pace;
    int m_ticks = 0;
    std::vector<Moved> m_before, m_now;
    std::vector<Flame> m_flames;
    std::array<bool, kBallFaces> m_burns{};
    float m_scroll = 0.0f;
};

}  // namespace rac3::agents_of_doom
