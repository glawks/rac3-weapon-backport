// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/agents_of_doom/parts.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <stdexcept>

namespace rac3::agents_of_doom {

namespace {
// Of this mod's own agent, which moves as one piece.
constexpr std::array<Vec, Parts::Count> kStill = {{{-0.12f, 0.0f, 0.1f}, {0.1f, 0.0f, 0.38f}, {0.1f, 0.2f, 0.45f}, {0.1f, -0.2f, 0.45f}, {0.1f, -0.19f, 0.3f}}};
constexpr std::size_t kMostPlaces = 1000;
}  // namespace

Vec PartPlaces::at(Part part, Move move, float ticks) const {
    const std::vector<Vec>& places = m_table[static_cast<std::size_t>(move)][static_cast<std::size_t>(part)];
    if (places.empty()) return kStill[static_cast<std::size_t>(part)];
    const float along = std::clamp(ticks / kSampleTicks, 0.0f, static_cast<float>(places.size() - 1));
    const auto from = static_cast<std::size_t>(along);
    const std::size_t to = std::min(from + 1, places.size() - 1);
    return places[from] + (places[to] - places[from]) * (along - static_cast<float>(from));
}

Bytes PartPlaces::file(const Table& table) {
    Bytes out;
    const auto put = [&](const auto& value) {
        std::uint8_t raw[sizeof value];
        std::memcpy(raw, &value, sizeof value);
        out.insert(out.end(), raw, raw + sizeof value);
    };
    for (const auto& move : table) {
        put(static_cast<std::uint32_t>(move.front().size()));
        for (const std::vector<Vec>& places : move) {
            for (const Vec& p : places) put(p.x), put(p.y), put(p.z);
        }
    }
    return out;
}

PartPlaces::Table PartPlaces::from_file(const Bytes& file) {
    std::size_t at = 0;
    const auto take = [&](auto& value) {
        if (file.size() - at < sizeof value) throw std::runtime_error("the places of an agent's parts end too early");
        std::memcpy(&value, file.data() + at, sizeof value);
        at += sizeof value;
    };
    Table table;
    for (auto& move : table) {
        std::uint32_t count = 0;
        take(count);
        if (count == 0 || count > kMostPlaces) throw std::runtime_error("an agent's movement of a strange length");
        for (std::vector<Vec>& places : move) {
            for (std::uint32_t i = 0; i < count; ++i) {
                Vec p;
                take(p.x), take(p.y), take(p.z);
                if (!std::isfinite(length(p)) || length(p) > 20.0f) throw std::runtime_error("an agent's part is nowhere near it");
                places.push_back(p);
            }
        }
    }
    return table;
}

}  // namespace rac3::agents_of_doom
