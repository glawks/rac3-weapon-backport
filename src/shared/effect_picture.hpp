// SPDX-License-Identifier: GPL-3.0-or-later
// A picture for an effect, as both games keep theirs: 8 bits a point into 256 colours, with an
// opacity of 128 for full. No engine calls here.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace rac3 {

struct EffectPicture {
    static constexpr std::size_t kPalette = 256 * 4;

    int width = 0, height = 0;           // powers of 2, 8 to 256
    std::vector<std::uint8_t> palette;   // red, green, blue and opacity of each, in the console's order
    std::vector<std::uint8_t> pixels;    // row by row from the top

    // Where the console keeps colour `index`, and which one is there: the same swap both ways.
    static std::size_t console_order(std::size_t index) { return (index & 0xE7) | (index & 8) << 1 | (index & 16) >> 1; }

    bool valid() const {
        const auto side = [](int n) { return n >= 8 && n <= 256 && (n & (n - 1)) == 0; };
        return side(width) && side(height) && palette.size() == kPalette &&
               pixels.size() == static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    }

    // Its opacity at `u`, `v` (0 to 1 across it, and no further), 1 for full, between its points as the
    // renderer has it.
    float opacity(float u, float v) const {
        const float x = std::clamp(u, 0.0f, 1.0f) * static_cast<float>(width) - 0.5f;
        const float y = std::clamp(v, 0.0f, 1.0f) * static_cast<float>(height) - 0.5f;
        const int left = static_cast<int>(std::floor(x)), top = static_cast<int>(std::floor(y));
        const auto at = [&](int px, int py) {
            const auto row = static_cast<std::size_t>(std::clamp(py, 0, height - 1)) * static_cast<std::size_t>(width);
            const std::uint8_t index = pixels[row + static_cast<std::size_t>(std::clamp(px, 0, width - 1))];
            return static_cast<float>(palette[console_order(index) * 4 + 3]) / 128.0f;
        };
        const float across = x - static_cast<float>(left), down = y - static_cast<float>(top);
        const float upper = at(left, top) + (at(left + 1, top) - at(left, top)) * across;
        const float lower = at(left, top + 1) + (at(left + 1, top + 1) - at(left, top + 1)) * across;
        return std::min(upper + (lower - upper) * down, 1.0f);
    }

    // As a file of this mod's, and back. Throws std::runtime_error for anything else.
    std::vector<std::uint8_t> file() const {
        std::vector<std::uint8_t> out = {'R', '3', 'E', 'P', static_cast<std::uint8_t>(width - 1), static_cast<std::uint8_t>(height - 1)};
        out.insert(out.end(), palette.begin(), palette.end());
        out.insert(out.end(), pixels.begin(), pixels.end());
        return out;
    }
    static EffectPicture from_file(const std::vector<std::uint8_t>& data) {
        if (data.size() < 6 + kPalette || std::memcmp(data.data(), "R3EP", 4) != 0) throw std::runtime_error("no effect picture");
        EffectPicture p;
        p.width = data[4] + 1, p.height = data[5] + 1;
        const auto body = data.begin() + 6;
        p.palette.assign(body, body + kPalette);
        p.pixels.assign(body + kPalette, data.end());
        if (!p.valid()) throw std::runtime_error("an effect picture of a strange size");
        return p;
    }
};

}  // namespace rac3
