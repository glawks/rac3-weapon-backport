// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/spitting_hydra/pictures.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace rac3::spitting_hydra {

namespace {
constexpr int kSide = 32;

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
        colour[3] = mask ? static_cast<std::uint8_t>((i * 128 + 127) / 255) : 128;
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
    std::vector<EffectPicture> all(kArts);
    const auto put = [&](Art which, EffectPicture p) { all[static_cast<std::size_t>(which)] = std::move(p); };
    // A ring with four notches.
    put(Art::Mark, made(true, [](float x, float y) {
        const float r = std::hypot(x, y);
        return smooth(1.0f, 0.88f, r) * smooth(0.58f, 0.7f, r) * (std::fabs(std::cos(2.0f * std::atan2(y, x))) > 0.3f ? 1.0f : 0.0f);
    }));
    put(Art::Band, made(false, [](float, float y) { return smooth(1.0f, 0.0f, std::fabs(y)); }));
    put(Art::Flash, made(false, [&](float x, float y) {
        const float rays = std::max(smooth(0.15f, 0.0f, std::fabs(x)), smooth(0.15f, 0.0f, std::fabs(y)));
        return soft(x, y) * (0.4f + 0.6f * rays);
    }));
    put(Art::Ring, made(true, [](float x, float y) {
        const float r = std::hypot(x, y);
        return smooth(1.0f, 0.88f, r) * smooth(0.7f, 0.88f, r);
    }));
    put(Art::Halo, made(true, soft));
    // Its near end is on top: bright a third of the way down, with a long thin tip, which is red.
    EffectPicture ray = made(false, [](float x, float y) {
        const float wide = smooth(-1.0f, -0.6f, y) * (1.0f - 0.85f * smooth(-0.4f, 1.0f, y));
        return wide <= 0.0f ? 0.0f : smooth(wide, 0.0f, std::fabs(x)) * smooth(-1.0f, -0.4f, y) * smooth(1.0f, -0.4f, y);
    });
    for (std::size_t i = 0; i < 256; ++i) {
        std::uint8_t* const colour = &ray.palette[EffectPicture::console_order(i) * 4];
        const float light = static_cast<float>(i) / 255.0f;
        colour[0] = static_cast<std::uint8_t>(255.0f * std::sqrt(light));
        colour[1] = colour[2] = static_cast<std::uint8_t>(255.0f * light * light);
    }
    put(Art::Ray, std::move(ray));
    // Uneven, so that a few of them turned at random look like a cloud.
    put(Art::Cloud, made(true, [&](float x, float y) {
        const float r = std::hypot(x, y), a = std::atan2(y, x);
        return soft(x, y) * soft(x, y) * (0.75f + 0.25f * std::sin(5.0f * a + 4.0f * r) * std::cos(3.0f * a - 7.0f * r));
    }));
    put(Art::Disc, made(true, [](float x, float y) { return smooth(0.6f, 0.25f, std::hypot(x, y)); }));
    return all;
}

}  // namespace rac3::spitting_hydra
