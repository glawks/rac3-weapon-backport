// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/plasma_whip/pictures.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace rac3::plasma_whip {

namespace {
constexpr int kSide = 32;

float smooth(float from, float to, float x) {
    const float t = std::clamp((x - from) / (to - from), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// `value(x, y)`, 0 to 1, with both from -1 to 1: how bright and how opaque it is there.
template <class Value>
EffectPicture made(Value value) {
    EffectPicture p;
    p.width = p.height = kSide;
    p.palette.resize(EffectPicture::kPalette);
    for (std::size_t i = 0; i < 256; ++i) {
        std::uint8_t* const colour = &p.palette[EffectPicture::console_order(i) * 4];
        colour[0] = colour[1] = colour[2] = static_cast<std::uint8_t>(255);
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

float rim(float x, float y, float inner, float outer) {
    const float r = std::hypot(x, y), middle = (inner + outer) * 0.5f, half = (outer - inner) * 0.5f;
    return smooth(1.0f, 0.0f, std::fabs(r - middle) / half);
}
}  // namespace

std::vector<EffectPicture> own_pictures() {
    std::vector<EffectPicture> all(kArts);
    const auto put = [&](Art which, EffectPicture p) { all[static_cast<std::size_t>(which)] = std::move(p); };
    const auto lump = [](float x, float y) {
        const float a = std::atan2(y, x);
        return smooth(1.0f, 0.0f, std::hypot(x, y) * (1.1f + 0.15f * std::sin(3.0f * a + 1.0f) * std::cos(2.0f * a)));
    };
    const auto dot = [](float x, float y) { return smooth(1.0f, 0.0f, std::hypot(x, y)); };
    // Bands along x, which fit end to end.
    put(Art::Rope, made([](float x, float y) { return smooth(1.0f, 0.2f, std::fabs(y)) * (0.75f + 0.25f * std::cos(3.1415927f * 2.0f * x + 3.0f * y)); }));
    put(Art::Strand, made([](float, float y) { return smooth(1.0f, 0.0f, std::fabs(y)); }));
    put(Art::Mark, made([&](float x, float y) { return dot(x, y); }));
    put(Art::Flame, made([](float x, float y) { return smooth(1.0f, 0.2f, std::fabs(y)) * (0.6f + 0.4f * std::cos(3.1415927f * 3.0f * x + 2.0f * y)); }));
    put(Art::Trail, made([](float, float y) { return smooth(1.0f, 0.4f, std::fabs(y)); }));
    put(Art::Fire, made([&](float x, float y) { return lump(x, y); }));
    put(Art::Frost, made([&](float x, float y) { return lump(y, x) * 0.6f + dot(x * 2.0f, y * 2.0f) * 0.4f; }));
    put(Art::Dark, made([&](float x, float y) { return lump(x, y); }));
    put(Art::Smoke, made([&](float x, float y) { return lump(x, y) * 0.8f; }));
    put(Art::Spark, made([&](float x, float y) { return dot(x, y) + smooth(0.35f, 0.1f, std::hypot(x, y)); }));
    put(Art::Rock, made([](float x, float y) { return smooth(0.9f, 0.75f, std::max(std::fabs(x + 0.3f * y), std::fabs(y - 0.2f * x))); }));
    for (const Art wisp : {Art::Wisp1, Art::Wisp2, Art::Wisp3, Art::Wisp4}) put(wisp, made([&](float x, float y) { return lump(x, y) * 0.7f; }));
    put(Art::Ring, made([](float x, float y) { return rim(x, y, 0.55f, 1.0f); }));
    return all;
}

}  // namespace rac3::plasma_whip
