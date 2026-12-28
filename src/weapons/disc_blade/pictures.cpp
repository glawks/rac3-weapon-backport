// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/disc_blade/pictures.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace rac3::disc_blade {

namespace {
constexpr int kSide = 64;

float smooth(float from, float to, float x) {
    const float t = std::clamp((x - from) / (to - from), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// A light as bright as `value(x, y)`, 0 to 1, with both from -1 to 1.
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
    const auto soft = [](float x, float y) { return smooth(1.0f, 0.0f, std::hypot(x, y)); };
    // Along x, so that its pieces join: bright at both edges, as a disc leaves it.
    const auto band = [](float edge) {
        return light([edge](float, float y) {
            const float off = std::fabs(y);
            return smooth(1.0f, 0.92f, off) * (0.35f + edge * smooth(0.5f, 0.9f, off));
        });
    };
    std::vector<EffectPicture> all(kArts);
    const auto put = [&](Art which, EffectPicture p) { all[static_cast<std::size_t>(which)] = std::move(p); };
    put(Art::Ribbon, band(0.3f));
    put(Art::LaterRibbon, band(0.45f));
    put(Art::LastRibbon, band(0.6f));
    put(Art::Core, light([&](float x, float y) { return soft(x, y) * 0.4f + smooth(0.5f, 0.1f, std::hypot(x, y)); }));
    put(Art::Star, light([&](float x, float y) {
        const float rays = std::max(smooth(0.12f, 0.0f, std::fabs(x)), smooth(0.12f, 0.0f, std::fabs(y)));
        return soft(x, y) * (0.4f + 0.6f * rays);
    }));
    put(Art::Glow, light(soft));
    return all;
}

}  // namespace rac3::disc_blade
