// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/rift_inducer/pictures.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace rac3::rift_inducer {

namespace {
constexpr int kSide = 64;
constexpr float kPi = 3.1415927f;

float smooth(float from, float to, float x) {
    const float t = std::clamp((x - from) / (to - from), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// `value(x, y)`, 0 to 1, with both from -1 to 1. A mask is white with that opacity, and a light has its
// brightness too.
template <class Value>
EffectPicture made(bool mask, Value value) {
    EffectPicture p;
    p.width = p.height = kSide;
    p.palette.resize(EffectPicture::kPalette);
    for (std::size_t i = 0; i < 256; ++i) {
        std::uint8_t* const colour = &p.palette[EffectPicture::console_order(i) * 4];
        colour[0] = colour[1] = colour[2] = mask ? 255 : static_cast<std::uint8_t>(i);
        colour[3] = static_cast<std::uint8_t>((i * 128 + 127) / 255);
    }
    for (int y = 0; y < kSide; ++y) {
        for (int x = 0; x < kSide; ++x) {
            const auto across = [](int n) { return (static_cast<float>(n) + 0.5f) * 2.0f / kSide - 1.0f; };
            p.pixels.push_back(static_cast<std::uint8_t>(std::lround(std::clamp(value(across(x), across(y)), 0.0f, 1.0f) * 255.0f)));
        }
    }
    return p;
}

// Arms that wind around the middle and fade out at the rim.
float arms(float x, float y, float count, float winding) {
    const float r = std::hypot(x, y);
    const float wave = 0.5f + 0.5f * std::cos(count * std::atan2(y, x) + winding * r);
    return wave * wave * smooth(1.0f, 0.55f, r) * smooth(0.0f, 0.2f, r);
}
}  // namespace

std::vector<EffectPicture> own_pictures() {
    const auto soft = [](float x, float y) { return smooth(1.0f, 0.0f, std::hypot(x, y)); };
    std::vector<EffectPicture> all(kArts);
    const auto put = [&](Art which, EffectPicture p) { all[static_cast<std::size_t>(which)] = std::move(p); };
    put(Art::Glow, made(false, soft));
    put(Art::Core, made(false, [&](float x, float y) { return soft(x, y) * 0.4f + smooth(0.5f, 0.1f, std::hypot(x, y)); }));
    // The same on its left as on its right, as it runs along a ray.
    put(Art::Beam, made(false, [](float x, float y) {
        return smooth(1.0f, 0.0f, std::fabs(y)) * (0.7f + 0.2f * std::cos(2.0f * kPi * x) + 0.1f * std::cos(6.0f * kPi * x));
    }));
    put(Art::Star, made(false, [&](float x, float y) {
        const float rays = std::max(smooth(0.12f, 0.0f, std::fabs(x)), smooth(0.12f, 0.0f, std::fabs(y)));
        return soft(x, y) * (0.4f + 0.6f * rays);
    }));
    put(Art::Ring, made(true, [](float x, float y) {
        const float r = std::hypot(x, y);
        return smooth(1.0f, 0.85f, r) * smooth(0.45f, 0.7f, r);
    }));
    put(Art::Flame, made(false, [](float x, float y) {
        return smooth(1.0f, 0.0f, std::fabs(y) / (0.35f + 0.3f * (x + 1.0f))) * smooth(-1.0f, 0.2f, x) * smooth(1.0f, 0.6f, x);
    }));
    put(Art::Halo, made(false, [](float x, float y) {
        const float r = std::hypot(x, y);
        return smooth(0.95f, 0.75f, r) * smooth(0.55f, 0.75f, r);
    }));
    put(Art::DiscMask, made(true, [](float x, float y) { return smooth(0.75f, 0.45f, std::hypot(x, y)); }));
    put(Art::Disc, made(false, [](float x, float y) { return arms(x, y, 3.0f, 7.0f); }));
    put(Art::Swirl, made(false, [](float x, float y) { return arms(x, y, 2.0f, 5.0f); }));
    put(Art::Spiral, made(false, [](float x, float y) { return arms(x, y, 4.0f, 10.0f); }));
    // Nothing at its top, a lens's rim, and all from a little below it to its bottom, the middle, as RAC3's is.
    put(Art::LensMask, made(true, [](float, float y) { return smooth(-1.0f, -0.75f, y); }));
    return all;
}

}  // namespace rac3::rift_inducer
