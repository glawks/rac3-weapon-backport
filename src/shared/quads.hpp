// SPDX-License-Identifier: GPL-3.0-or-later
// Four-cornered pieces of an effect's picture in the level, which the games' own glows, beams and
// rings are made of. No engine calls here: game_quads.hpp draws them.
#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <vector>

#include "shared/vec.hpp"

namespace rac3 {

struct Uv {
    float u = 0.0f, v = 0.0f;
};

struct Quad {
    enum class Blend {
        Cover,  // over what is behind it, by its opacity
        Add,    // light on top of it
        Third,  // RAC2's own blend 3
    };
    static constexpr int kBehind = -1;  // `picture`: the level as drawn so far, `uv` being places on the screen

    struct Corner {
        Vec at;
        std::uint32_t colour = 0x80808080;  // 0xAABBGGRR, 0x80 for as the picture has it
        Uv uv;
    };
    std::array<Corner, 4> corners;  // two along one side, then the two across from them
    int picture = kBehind;
    Blend blend = Blend::Add;
    // Whether what is drawn later and further off is hidden where this is strong: from 0x60 of opacity on.
    bool hides = true;
};
using Quads = std::vector<Quad>;

// Where a point of the level is on the screen, 0 to 1 both ways.
using OnScreen = std::function<Uv(Vec)>;

}  // namespace rac3
