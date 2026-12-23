// SPDX-License-Identifier: GPL-3.0-or-later
// The Rift Inducer's shots and the black holes they open: RAC3's rift_spawn and rift_update
// (func_L01_00374790 and func_L01_003749E8, NTSC-U func_L01_00373990) and the six places for open
// holes (func_L01_003778D0 to func_L01_003779C8). They hurt nothing yet.
// No engine calls here, so tests can run it.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"

namespace rac3::rift_inducer {

constexpr std::size_t kMostOpen = 6;
constexpr float kMinSpeed = 60.0f, kMaxSpeed = 80.0f;  // units a second, at random

// What RAC3 counts in ticks. PAL's 50 a second and NTSC-U's 60 have their own numbers.
struct Pace {
    float rate;      // ticks a second
    float turn;      // radians a tick, of the sway
    float drag;      // the speed left after a tick
    int flight;      // the tick a shot opens on
    int open;        // the tick a hole with nothing in it starts to close on
    int closing;     // the tick it is gone on
};
constexpr Pace kPal = {50.0f, 0.6981317f, 0.904f, 30, 501, 18};
constexpr Pace kNtsc = {60.0f, 0.58177644f, 0.92f, 36, 601, 21};

struct Rift {
    enum class State { Flying, Opening, Open, Closing };

    State state = State::Flying;
    Vec position;
    Vec velocity;        // units a tick
    Vec sway_up, sway_side;
    float rotation = 0.0f;
    int timer = 0;       // ticks
    float radius = 0.0f; // of the hole
    std::uint32_t id = 0;
    int look = -1;       // for whoever draws it

    bool flying() const { return state == State::Flying; }
};

class Rifts {
public:
    explicit Rifts(const Pace& pace, std::uint32_t seed = 1) : m_pace(pace), m_random(seed) {}

    // A shot from `from` along the unit vector `along`. `up` is the level's up there and `side` the
    // hero's own side, the two ways it sways.
    void launch(Vec from, Vec along, Vec up, Vec side);

    // One game tick. The ones that are over are taken out after `gone(rift)`.
    template <class Gone>
    void tick(Vec hero, World& world, Gone gone) {
        for (std::size_t i = 0; i < m_all.size(); ++i) {
            // One that has to make room may come before or after this one, so nothing moves yet.
            m_over[i] = !step(m_all[i], hero, world);
        }
        std::size_t kept = 0;
        for (std::size_t i = 0; i < m_all.size(); ++i) {
            if (m_over[i]) {
                gone(m_all[i]);
            } else {
                m_all[kept++] = m_all[i];
            }
        }
        m_all.resize(kept);
        m_over.resize(kept);
    }

    std::vector<Rift>& all() { return m_all; }
    void clear();

private:
    bool step(Rift& r, Vec hero, World& world);
    bool fly(Rift& r, World& world);
    void open(Rift& r);
    void make_room();
    void leave_place(const Rift& r);

    Pace m_pace;
    Random m_random;
    std::vector<Rift> m_all;
    std::vector<bool> m_over;                       // as long as m_all
    std::array<std::uint32_t, kMostOpen> m_open{};  // the ids of the open ones, 0 for a free place
    std::uint32_t m_last_id = 0;
};

}  // namespace rac3::rift_inducer
