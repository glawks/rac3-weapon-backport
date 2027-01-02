// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/infector/pictures.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace rac3::infector {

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
    put(Art::MarkFirst, made([](float x, float y) { return rim(x, y, 0.75f, 1.0f); }));
    put(Art::MarkSecond, made([](float x, float y) {
        return rim(x, y, 0.45f, 0.7f) * (std::fabs(std::cos(2.0f * std::atan2(y, x))) > 0.35f ? 1.0f : 0.0f);
    }));
    // Uneven, so that some of them turned at random do not look like discs.
    put(Art::Smoke, made([](float x, float y) {
        const float a = std::atan2(y, x);
        return smooth(1.0f, 0.0f, std::hypot(x, y) * (1.1f + 0.15f * std::sin(3.0f * a + 1.0f) * std::cos(2.0f * a))) * 0.8f;
    }));
    put(Art::Glob, made([](float x, float y) { return smooth(0.95f, 0.35f, std::hypot(x, y * 1.15f)); }));
    put(Art::Bubble, made([](float x, float y) {
        return rim(x, y, 0.6f, 0.95f) * 0.8f + smooth(0.9f, 0.0f, std::hypot(x, y)) * 0.25f + smooth(0.25f, 0.0f, std::hypot(x + 0.35f, y + 0.35f));
    }));
    put(Art::Spark, made([](float x, float y) { return smooth(1.0f, 0.0f, std::hypot(x, y)) + smooth(0.35f, 0.1f, std::hypot(x, y)); }));
    put(Art::Ring, made([](float x, float y) { return rim(x, y, 0.55f, 1.0f); }));
    put(Art::Shadow, made([](float x, float y) { return smooth(1.0f, 0.45f, std::hypot(x, y)); }));
    return all;
}

}  // namespace rac3::infector
