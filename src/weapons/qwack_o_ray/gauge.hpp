// SPDX-License-Identifier: GPL-3.0-or-later
// How long the enemy under the ray still holds out: RAC3's bar at the right of the screen (screen_gauge_draw, kind 1). No
// engine calls here.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "weapons/qwack_o_ray/pace.hpp"

namespace rac3::qwack_o_ray {

class Gauge {
public:
    // A rectangle on a screen of 512 by 448, its colour 0xRRGGBBAA.
    struct Part {
        float x, y, width, height;
        std::uint32_t colour;
    };

    explicit Gauge(Pace pace) : m_pace(pace) {}

    void hide() { m_shown = 0; }
    // One tick, `left` being 0 to 1. It fades in and out.
    void tick(bool on, float left) {
        m_shown = std::clamp(m_shown + (on ? 1 : -1), 0, kFades);
        if (on) m_left = std::clamp(left, 0.0f, 1.0f);
        // It flickers faster the less is left.
        m_phase = std::remainder(m_phase + m_pace.a_tick((1440.0f + (360.0f - 1440.0f) * m_left) * 0.017453292f), 2.0f * 3.14159265f);
    }

    std::vector<Part> parts() const {
        if (m_shown == 0) return {};
        constexpr float kX = 476.0f, kWide = 12.0f, kTop = 128.0f, kHigh = 157.0f, kEdge = 2.0f;
        const float seen = static_cast<float>(m_shown) / kFades, t = std::sin(m_phase) * 0.5f + 0.5f;
        const auto colour = [&](float red, float green, float blue, float opacity) {
            const auto byte = [](float v) { return static_cast<std::uint32_t>(std::lround(std::clamp(v, 0.0f, 255.0f))); };
            return byte(red) << 24 | byte(green) << 16 | byte(blue) << 8 | byte(opacity * seen * 255.0f / 128.0f);
        };
        // The frame is a picture of RAC3's HUD there, and plain lines in its two colours here.
        const std::uint32_t outer = colour(183, 101, 20, 102), inner = colour(222, 153, 34, 51);
        std::vector<Part> all = {
            {kX - kEdge, kTop - kEdge, kWide + 2 * kEdge, kEdge, outer},
            {kX - kEdge, kTop + kHigh, kWide + 2 * kEdge, kEdge, outer},
            {kX - kEdge, kTop, kEdge, kHigh, outer},
            {kX + kWide, kTop, kEdge, kHigh, outer},
            {kX, kTop, kWide, kHigh, inner},
        };
        // From 0x60FFFFFF to 0x40FFC0A0.
        if (m_left > 0.0f) all.push_back({kX, kTop + kHigh * (1.0f - m_left), kWide, kHigh * m_left, colour(255 - 95 * t, 255 - 63 * t, 255, 96 - 32 * t)});
        return all;
    }

private:
    static constexpr int kFades = 10;
    Pace m_pace;
    int m_shown = 0;
    float m_left = 1.0f, m_phase = 0.0f;
};

}  // namespace rac3::qwack_o_ray
