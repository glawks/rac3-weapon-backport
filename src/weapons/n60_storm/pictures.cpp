// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/n60_storm/pictures.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace rac3::n60_storm {

namespace {
constexpr int kSide = 32;

float smooth(float from, float to, float x) {
    const float t = std::clamp((x - from) / (to - from), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// `value(x, y)`, 0 to 1, with both from -1 to 1: how bright and how opaque it is there. `tint` is the colour at half
// brightness, which goes to white from there.
template <class Value>
EffectPicture made(Value value, std::array<float, 3> tint = {0.5f, 0.5f, 0.5f}) {
    EffectPicture p;
    p.width = p.height = kSide;
    p.palette.resize(EffectPicture::kPalette);
    for (std::size_t i = 0; i < 256; ++i) {
        std::uint8_t* const colour = &p.palette[EffectPicture::console_order(i) * 4];
        const float light = static_cast<float>(i) / 255.0f;
        for (std::size_t c = 0; c < 3; ++c) {
            const float here = light < 0.5f ? tint[c] * light * 2.0f : tint[c] + (1.0f - tint[c]) * (light - 0.5f) * 2.0f;
            colour[c] = static_cast<std::uint8_t>(std::lround(here * 255.0f));
        }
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
    constexpr std::array<float, 3> kOrange = {1.0f, 0.45f, 0.05f};
    const auto soft = [](float x, float y) { return smooth(1.0f, 0.0f, std::hypot(x, y)); };
    const auto star = [&](float x, float y) {
        const float rays = std::max(smooth(0.12f, 0.0f, std::fabs(x)), smooth(0.12f, 0.0f, std::fabs(y)));
        return soft(x, y) * (0.3f + 0.7f * rays) + smooth(0.3f, 0.0f, std::hypot(x, y));
    };
    // Uneven, so that a few of them turned at random look like a fire.
    const auto flame = [&](float x, float y) {
        const float a = std::atan2(y, x);
        return soft(x * 1.2f, y * 1.2f) * (0.8f + 0.2f * std::sin(3.0f * a + 1.0f) * std::cos(5.0f * a));
    };
    const auto band = [](float, float y) { return smooth(1.0f, 0.0f, std::fabs(y)); };
    std::vector<EffectPicture> all(kArts);
    const auto put = [&](Art which, EffectPicture p) { all[static_cast<std::size_t>(which)] = std::move(p); };
    put(Art::Cross, made(star));
    put(Art::Star, made(star));
    put(Art::Core, made(soft));
    put(Art::Halo, made(soft));
    // Bright at its head, the end at +x.
    put(Art::Streak, made([&](float x, float y) { return band(0.0f, y * 1.6f) * smooth(-1.0f, 0.7f, x) * smooth(1.0f, 0.7f, x); }, kOrange));
    put(Art::Tail, made(band));
    put(Art::Burst, made([&](float x, float y) {
        const float a = std::atan2(y, x);
        return soft(x, y) * (0.5f + 0.5f * std::cos(6.0f * a));
    }));
    put(Art::Band, made(band));
    put(Art::Fire, made(flame, kOrange));
    put(Art::Glint, made(star));
    for (const Art a : {Art::Trail1, Art::Trail2}) put(a, made(soft));
    for (const Art a : {Art::Pop0, Art::Pop1, Art::Pop2, Art::Pop4}) put(a, made(flame));
    put(Art::Lamp, made(soft));
    return all;
}

}  // namespace rac3::n60_storm
