// SPDX-License-Identifier: GPL-3.0-or-later
// The whip's handle thrown ahead, spinning, and back to his hand: whip_throw and states 10 and 11 of wrench_update
// (NTSC-U func_L01_00338088 in rac3-decomp). No engine calls here.
#pragma once

#include <algorithm>
#include <cmath>

#include "shared/vec.hpp"
#include "weapons/plasma_whip/pace.hpp"
#include "weapons/plasma_whip/rope.hpp"

namespace rac3::plasma_whip {

class Flight {
public:
    // The game's side of it.
    class Level {
    public:
        virtual ~Level() = default;
        virtual bool floor(Vec above, float& height) = 0;
        virtual bool wall(Vec from, Vec to) = 0;
    };

    explicit Flight(Pace pace) : m_pace(pace) {}

    bool away() const { return m_away; }
    void stop() { m_away = false; }

    // From `at` along `way`, a unit vector.
    void start(Vec at, Vec way) {
        m_away = true, m_returns = false;
        m_way = way, m_speed = m_pace.a_tick(23.0f), m_pull = 0.0f;
        m_grip.at = at, m_grip.x = unit(way), m_grip.y = unit(cross({0.0f, 0.0f, 1.0f}, m_grip.x), {0.0f, 1.0f, 0.0f});
        m_grip.z = cross(m_grip.x, m_grip.y);
    }

    // One game tick. `hand` is where it goes back to. False once it is there, or lost.
    bool tick(Vec hand, Level& level) {
        constexpr Vec kUp = {0.0f, 0.0f, 1.0f};
        const float turn = m_pace.a_tick(1400.0f * 0.017453292f);
        m_grip.x = turned(m_grip.x, kUp, turn), m_grip.y = turned(m_grip.y, kUp, turn), m_grip.z = turned(m_grip.z, kUp, turn);
        float height = 0.0f;
        if (level.floor(m_grip.at + Vec{0.0f, 0.0f, 0.5f}, height) && m_grip.at.z - height < 0.8f) {
            const float to = height + 0.55f;
            float& z = m_grip.at.z;
            z = z < to ? std::min(z + m_pace.a_tick(4.0f), to) : std::max(z - m_pace.a_tick(1.0f), to);
        }
        const Vec from = m_grip.at;
        const float harder = m_pace.pal ? 1.728f : 1.0f;  // a speed that grows by more each tick
        if (!m_returns) {
            m_grip.at = m_grip.at + m_way * m_speed;
            m_pull += 0.000787037f * harder;
            m_speed = std::max(0.0f, m_speed - m_pull);
            if (m_speed == 0.0f) m_returns = true;
        } else {
            const Vec back = hand - m_grip.at;
            m_pull += 0.00025f * harder;
            m_speed += m_pull;
            const float left = length(back);
            if (left <= m_speed || left > 32.0f) {
                m_away = false;
                return false;
            }
            m_grip.at = m_grip.at + back * (m_speed / left);
        }
        // Off a wall it comes back. On its way back nothing stops it.
        if (!m_returns && level.wall(from, m_grip.at)) m_returns = true, m_speed *= 0.5f;
        return true;
    }

    const Grip& grip() const { return m_grip; }

private:
    Pace m_pace;
    bool m_away = false, m_returns = false;
    Vec m_way;
    float m_speed = 0.0f, m_pull = 0.0f;  // units a tick, and a tick more each tick
    Grip m_grip;
};

}  // namespace rac3::plasma_whip
