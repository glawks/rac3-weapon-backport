// SPDX-License-Identifier: GPL-3.0-or-later
// The glow RAC3 puts behind its missiles and the band of light they pull along: fx_glow_random_roll and
// fx_arc_glow (func_L01_00409B08 and func_L01_00409E70). No engine calls here: game_quads.hpp draws them.
#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>

#include "shared/quads.hpp"
#include "shared/random.hpp"
#include "shared/vec.hpp"

namespace rac3 {

// The numbers of the pictures they use in RAC3's list.
constexpr int kGlowPicture = 44, kArcPicture = 23;

// Three squares that face the eye, each half as wide as the last, turned at random each tick. `picture` is the
// place of kGlowPicture among what the quads are drawn with.
inline void random_roll_glow(Quads& out, int picture, Vec at, std::uint32_t colour, Vec eye, Random& random) {
    const Vec front = unit(eye - at), flat = unit(cross({0.0f, 0.0f, 1.0f}, front), {0.0f, 1.0f, 0.0f});
    const Vec side = turned(flat, front, random.between(-3.1415927f, 3.1415927f)), up = cross(front, side);
    const Vec middle = at + front * 0.25f;
    const auto square = [&](float half, std::uint32_t c) {
        Quad q;
        q.picture = picture;
        const Vec s = side * half, u = up * half;
        q.corners = {{{middle - s - u, c, {0.0f, 0.0f}}, {middle - s + u, c, {0.0f, 1.0f}}, {middle + s - u, c, {1.0f, 0.0f}}, {middle + s + u, c, {1.0f, 1.0f}}}};
        out.push_back(q);
    };
    const auto strong = [&](int from, int to) { return static_cast<std::uint32_t>(random.whole(from, to)) << 24; };
    const float half = 2.0f * random.between(0.3f, 0.4f);
    // Half of its red and blue. RAC3 shifts the green by 9, where 1 would halve it.
    square(half, strong(0x30, 0x40) | (colour >> 17 & 0x7F) << 16 | (colour >> 9 & 0x7F00) | (colour >> 1 & 0x7F));
    square(half * 0.5f, strong(0x40, 0x7F) | (colour & 0xFFFFFF));
    square(half * 0.25f, strong(0x40, 0x7F) | 0x7F7F7F);
}

// From `start` through `points`, narrower at each, with a wider and weaker band over it.
inline void arc_glow(Quads& out, int picture, Vec start, const std::array<Vec, 4>& points, std::uint32_t colour, Vec eye, Random& random) {
    constexpr float kPart = 0.25f;  // of the picture to a piece
    const bool flipped = !random.coin();
    const std::uint32_t rgb = colour & 0xFFFFFF;
    float half = random.between(0.2f, 0.45f);
    // On a missile the first point is the start itself, so there is nothing of the first piece to see.
    Vec along = unit(points[0] - start, unit(points[1] - points[0]));
    const auto across = [&](Vec at) { return unit(cross(eye - at, along), {0.0f, 0.0f, 1.0f}); };
    Vec at = start, side = across(start) * half;
    for (std::size_t i = 0; i < points.size(); ++i) {
        const bool last = i + 1 == points.size();
        // The last point keeps the way of the one before it.
        if (!last) along = unit(points[i + 1] - points[i], along);
        half *= 0.75f;
        const Vec next = points[i], next_side = across(next) * half;
        // The first piece has the picture's second part, as RAC3 has it.
        const float u = std::fmod(kPart * static_cast<float>(i + 1), 1.0f);
        const float top = flipped ? 1.0f : 0.0f;
        for (const auto& [wide, strength] : {std::pair{1.0f, 0x7F000000u}, std::pair{1.5f, 0x3F000000u}}) {
            const std::uint32_t near = rgb | strength, far = last ? rgb : near;
            Quad q;
            q.picture = picture;
            q.corners = {{{at + side * wide, near, {u, top}}, {at - side * wide, near, {u, 1.0f - top}},
                          {next + next_side * wide, far, {u + kPart, top}}, {next - next_side * wide, far, {u + kPart, 1.0f - top}}}};
            out.push_back(q);
        }
        at = next, side = next_side;
    }
}

}  // namespace rac3
