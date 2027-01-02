// SPDX-License-Identifier: GPL-3.0-or-later
// Where the parts of an agent are as it moves: taken from the joints of RAC3's own model, or about there for this mod's.
// No engine calls here.
#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "shared/rac3_data.hpp"
#include "shared/vec.hpp"
#include "weapons/agents_of_doom/agents.hpp"

namespace rac3::agents_of_doom {

constexpr std::size_t kMoves = 10;
constexpr float kSampleTicks = 2.0f;  // of 60 a second, between two places

class PartPlaces final : public Parts {
public:
    // For each movement, each part's places.
    using Table = std::array<std::array<std::vector<Vec>, Parts::Count>, kMoves>;

    Vec at(Part part, Move move, float ticks) const override;
    void use(Table table) { m_table = std::move(table); }

    static Bytes file(const Table& table);
    // Throws std::runtime_error for anything else.
    static Table from_file(const Bytes& file);

private:
    Table m_table;
};

}  // namespace rac3::agents_of_doom
