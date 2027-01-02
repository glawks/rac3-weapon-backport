// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/qwack_o_ray/parts.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <stdexcept>

namespace rac3::qwack_o_ray {

namespace {
constexpr std::size_t kMostPlaces = 1000;
// Of this mod's own duck, which moves as one piece.
constexpr std::array<Vec, kPoints> kStill = {{
    {0.0f, 0.0f, 0.1f}, {0.32f, 0.0f, 0.5f},
    {0.0f, 0.2f, 0.25f}, {-0.05f, 0.3f, 0.3f}, {-0.1f, 0.4f, 0.35f}, {-0.2f, 0.4f, 0.3f}, {-0.3f, 0.35f, 0.3f},
    {0.0f, -0.2f, 0.25f}, {-0.05f, -0.3f, 0.3f}, {-0.1f, -0.4f, 0.35f}, {-0.2f, -0.4f, 0.3f}, {-0.3f, -0.35f, 0.3f},
    {-0.35f, 0.0f, 0.3f}, {0.2f, 0.0f, 0.6f},
    {0.33f, 0.08f, 0.56f}, {0.33f, -0.08f, 0.56f},
    {0.25f, 0.0f, 0.45f}, {0.4f, 0.0f, 0.45f},
}};
}  // namespace

Vec Points::at(std::size_t point, int clip, float ticks) const {
    const std::vector<Vec>& places = m_table[std::min(static_cast<std::size_t>(std::max(clip, 0)), kMoves - 1)][point];
    if (places.empty()) return kStill[point];
    const float along = std::clamp(ticks / kSampleTicks, 0.0f, static_cast<float>(places.size() - 1));
    const auto from = static_cast<std::size_t>(along);
    const std::size_t to = std::min(from + 1, places.size() - 1);
    return places[from] + (places[to] - places[from]) * (along - static_cast<float>(from));
}

Bytes Points::file(const Table& table) {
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

Points::Table Points::from_file(const Bytes& file) {
    std::size_t at = 0;
    const auto take = [&](auto& value) {
        if (file.size() - at < sizeof value) throw std::runtime_error("the places of a duck's points end too early");
        std::memcpy(&value, file.data() + at, sizeof value);
        at += sizeof value;
    };
    Table table;
    for (auto& move : table) {
        std::uint32_t count = 0;
        take(count);
        if (count == 0 || count > kMostPlaces) throw std::runtime_error("a duck's movement of a strange length");
        for (std::vector<Vec>& places : move) {
            for (std::uint32_t i = 0; i < count; ++i) {
                Vec p;
                take(p.x), take(p.y), take(p.z);
                if (!std::isfinite(length(p)) || length(p) > 20.0f) throw std::runtime_error("a duck's point is nowhere near it");
                places.push_back(p);
            }
        }
    }
    return table;
}

}  // namespace rac3::qwack_o_ray
