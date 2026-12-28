// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/annihilator/pictures.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace rac3::annihilator {

namespace {
constexpr int kSide = 64;

// A light, `value(x, y)` strong from 0 to 1, with x and y from -1 to 1.
template <class Value>
EffectPicture light(Value value) {
    EffectPicture p;
    p.width = p.height = kSide;
    p.palette.resize(EffectPicture::kPalette);
    for (std::size_t i = 0; i < 256; ++i) {
        std::uint8_t* const colour = &p.palette[EffectPicture::console_order(i) * 4];
        colour[0] = colour[1] = colour[2] = static_cast<std::uint8_t>(i);
        colour[3] = static_cast<std::uint8_t>((i * 128 + 127) / 255);
    }
    const auto across = [](int n) { return (static_cast<float>(n) + 0.5f) * 2.0f / kSide - 1.0f; };
    for (int y = 0; y < kSide; ++y) {
        for (int x = 0; x < kSide; ++x) {
            p.pixels.push_back(static_cast<std::uint8_t>(std::lround(std::clamp(value(across(x), across(y)), 0.0f, 1.0f) * 255.0f)));
        }
    }
    return p;
}
}  // namespace

std::vector<EffectPicture> own_pictures() {
    return {light([](float x, float y) { return std::pow(std::max(0.0f, 1.0f - std::hypot(x, y)), 1.5f); }),
            // The same on its left as on its right, as it runs along the band.
            light([](float x, float y) {
                return std::pow(std::max(0.0f, 1.0f - std::fabs(y)), 1.5f) * (0.8f + 0.2f * std::cos(3.1415927f * x));
            })};
}

}  // namespace rac3::annihilator
