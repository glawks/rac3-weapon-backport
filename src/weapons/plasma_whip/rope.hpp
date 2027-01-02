// SPDX-License-Identifier: GPL-3.0-or-later
// The whip itself: nine links that follow the handle, each a little later than the one before. whip_rope_ends,
// whip_rope_lag, whip_link_place and the rope's part of plasma_whip_update (NTSC-U func_L01_00357778, func_L01_00356110
// and others in rac3-decomp). No engine calls here, so tests can run it.
#pragma once

#include <array>
#include <cstddef>
#include <functional>

#include "shared/vec.hpp"
#include "weapons/plasma_whip/pace.hpp"

namespace rac3::plasma_whip {

// Where the handle is, and its axes: the whip leaves along x.
struct Grip {
    Vec at, x, y, z;
};

struct Link {
    Vec at, along;       // the second is a unit vector
    Vec joint, point;    // where the next one starts, and the end of this one's piece of the whip
};

constexpr std::size_t kLinks = 9;

class Rope {
public:
    enum class Use { Rest, Swing, Slam, Thrown };
    struct Motion {
        Use use = Use::Rest;
        int timer = 0;          // ticks of this swing or slam
        bool last_swing = false;  // the third of three
    };
    // The height of the floor below a point. False when there is none near.
    using Floor = std::function<bool(Vec above, float& height)>;

    explicit Rope(Pace pace) : m_pace(pace) {}

    // Out of his hand.
    void put_away() { m_out = false; }
    bool out() const { return m_out; }

    void tick(const Grip& grip, const Motion& motion, const Floor& floor);

    // Whether what it touches is hit in this tick.
    bool strikes() const { return m_strikes; }
    // Swinging, slamming or thrown: its particles are wilder then.
    bool busy() const { return m_out && m_use != Use::Rest; }

    // Of the handle, from which the first link starts.
    Vec start() const { return m_start; }
    const std::array<Link, kLinks>& links() const { return m_links; }
    // The start of link `i`'s piece of the whip, from 0.
    Vec joint_before(std::size_t i) const { return i == 0 ? m_start : m_links[i - 1].joint; }
    // Where link `i` was to be before it lagged behind. The particles fly between the two.
    Vec wanted(std::size_t i) const { return m_wanted[i]; }

private:
    void stretch(const Motion& motion);
    void place(std::size_t i, Vec at, Vec along);

    Pace m_pace;
    bool m_out = false, m_strikes = false;
    Use m_use = Use::Rest;
    float m_stretch = 0.0f, m_lag = 0.0f;
    Vec m_handle, m_start;
    std::array<Link, kLinks> m_links;
    std::array<Vec, kLinks> m_wanted;
};

// Where the whip leaves the handle, in the handle's axes: joint 0 of class 6211 at 0.3 of its size.
constexpr Vec kHandleEnd = {0.2816f, -0.1394f, -0.0567f};

}  // namespace rac3::plasma_whip
