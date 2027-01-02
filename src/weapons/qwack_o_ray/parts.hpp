// SPDX-License-Identifier: GPL-3.0-or-later
// Where the points of V5's duck are as it moves, for its fire and its eyes: taken from the joints of RAC3's own model, or
// about there for this mod's. No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "shared/rac3_data.hpp"
#include "shared/vec.hpp"

namespace rac3::qwack_o_ray {

constexpr std::size_t kMoves = 7, kPoints = 18;
constexpr std::size_t kFirstBurning = 1, kLastBurning = 13, kFirstEye = 14, kLastEye = 15;
constexpr float kSampleTicks = 2.0f;  // of 60 a second, between two places

class Points {
public:
    // For each movement, each point's places.
    using Table = std::array<std::array<std::vector<Vec>, kPoints>, kMoves>;

    // In the duck's own axes, `ticks` into movement `clip`.
    Vec at(std::size_t point, int clip, float ticks) const;
    void use(Table table) { m_table = std::move(table); }

    static Bytes file(const Table& table);
    // Throws std::runtime_error for anything else.
    static Table from_file(const Bytes& file);

private:
    Table m_table;
};

}  // namespace rac3::qwack_o_ray
