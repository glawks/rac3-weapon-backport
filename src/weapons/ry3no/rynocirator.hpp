// SPDX-License-Identifier: GPL-3.0-or-later
// The RYNOCIRATOR's strike (V5 of the RY3NO): RAC3's "sun" at the point its missiles gather at. It
// stays unseen for half a second, shows 24 growing rays for about one more, and then hits the enemies
// around it all at once. After ryno_sun_spawn and ryno_sun_update (func_L01_003DEFE8 and
// func_L01_003DF1B0 in rac3-decomp). No engine calls here.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

#include "shared/targeting.hpp"
#include "shared/vec.hpp"

namespace rac3::ry3no {

// Where a strike looks for enemies: all the way round, 80 degrees up and down, 60 units far.
constexpr Cone kStrikeCone = {60.0f, 1.3962634f, 1.3962634f, true};
constexpr std::size_t kStrikeTargets = 32;

// Where the missiles gather, from the hero's chest and the way he faces: 10 ahead and 3 up.
constexpr float kRallyAhead = 10.0f, kRallyUp = 3.0f;

struct Strike {
    Vec place;
    std::uint32_t weapon = 0;  // whose hits they are: the framework's handle
    float damage = 0.0f;       // to each enemy it finds
    float delay = 0.0f;        // seconds until it is there: its volley's first missile brings it
    float unseen = 0.5f;       // 30 ticks of 60, or 25 of 50
    float build = 16.0f / 15.0f;  // 64 ticks of 60, or 53 of 50
    bool there = false;
    bool rays = false;         // it has the rays
};

struct Ray {
    Vec axis;  // it turns around this
    Vec along; // the way it points: a unit vector
};

class Strikes {
public:
    void start(Vec place, std::uint32_t weapon, float damage, float delay) {
        m_all.push_back({place, weapon, damage, delay});
    }

    // One game tick, seen from `eye`. A strike that is due is taken out after `due(strike)`.
    void tick(float seconds, Vec eye, const std::function<void(const Strike&)>& due);

    // What to draw. There is one set of rays, as in RAC3: a strike that comes while another has
    // them shows none, and any strike puts them out.
    const std::vector<Ray>& rays() const { return m_shown ? m_rays : m_none; }
    Vec rays_from() const { return m_rays_from; }
    float ray_length() const { return m_length; }
    // How much white it adds to the whole picture, 0 to 1 (func_L01_003DF558).
    float flash() const { return m_flash; }

    bool empty() const { return m_all.empty(); }
    void clear();

private:
    bool make_rays(Vec from, Vec eye);
    float random();  // -1 to 1

    std::vector<Strike> m_all;
    std::vector<Ray> m_rays, m_none;
    Vec m_rays_from;
    float m_length = 0.0f;
    bool m_shown = false;
    float m_flash = 0.0f;
    std::uint32_t m_random = 1;
};

}  // namespace rac3::ry3no
