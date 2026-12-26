// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/nitro_launcher/pictures.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace rac3::nitro_launcher {

namespace {
constexpr int kSide = 32;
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
    const auto across = [](int n) { return (static_cast<float>(n) + 0.5f) * 2.0f / kSide - 1.0f; };
    for (int y = 0; y < kSide; ++y) {
        for (int x = 0; x < kSide; ++x) {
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
    const auto rim = [](float x, float y, float inner, float outer) {
        const float r = std::hypot(x, y);
        return smooth(outer, outer - 0.12f, r) * smooth(inner - 0.12f, inner, r);
    };
    std::vector<EffectPicture> all(kArts);
    const auto put = [&](Art which, EffectPicture p) { all[static_cast<std::size_t>(which)] = std::move(p); };
    for (const Art a : {Art::Halo, Art::Glow, Art::CloudCore}) put(a, made(false, soft));
    for (const Art a : {Art::Spark, Art::Flash}) {
        put(a, made(false, [&](float x, float y) {
            const float rays = std::max(smooth(0.15f, 0.0f, std::fabs(x)), smooth(0.15f, 0.0f, std::fabs(y)));
            return soft(x, y) * (0.4f + 0.6f * rays);
        }));
    }
    // Bands and rays: the same on their left as on their right, as they run on.
    const auto band = [](float width, float ripple) {
        return made(false, [=](float x, float y) {
            return smooth(width, 0.0f, std::fabs(y)) * (1.0f - ripple + ripple * std::cos(2.0f * kPi * x));
        });
    };
    for (const Art a : {Art::Band, Art::GatherBand, Art::OuterBand, Art::Fan}) put(a, band(1.0f, 0.3f));
    for (const Art a : {Art::FireCore, Art::Bolt, Art::Streak, Art::SmokeRay, Art::SlowRay}) put(a, band(0.8f, 0.1f));
    put(Art::FireGlow, band(1.0f, 0.0f));
    put(Art::Ring, made(true, [&](float x, float y) { return rim(x, y, 0.6f, 1.0f); }));
    put(Art::DiscMask, made(true, [](float x, float y) { return smooth(0.75f, 0.45f, std::hypot(x, y)); }));
    put(Art::Disc, made(false, [](float x, float y) { return arms(x, y, 3.0f, 7.0f); }));
    put(Art::SwirlFirst, made(false, [](float x, float y) { return arms(x, y, 2.0f, 5.0f); }));
    put(Art::SwirlSecond, made(false, [](float x, float y) { return arms(x, y, 3.0f, 9.0f); }));
    put(Art::SwirlThird, made(false, [](float x, float y) { return arms(x, y, 2.0f, 7.0f); }));
    put(Art::SwirlFourth, made(false, [](float x, float y) { return arms(x, y, 4.0f, 10.0f); }));
    // Nothing at its top, a lens's rim, and all from a little below it to its bottom, the middle.
    put(Art::LensMask, made(true, [](float, float y) { return smooth(-1.0f, -0.75f, y); }));
    // The landing mark: a ring, and another with four notches.
    put(Art::MarkFirst, made(true, [&](float x, float y) { return rim(x, y, 0.8f, 1.0f); }));
    put(Art::MarkSecond, made(true, [&](float x, float y) {
        return rim(x, y, 0.5f, 0.7f) * (std::fabs(std::cos(2.0f * std::atan2(y, x))) > 0.35f ? 1.0f : 0.0f);
    }));
    return all;
}

EffectPicture shadow_picture() {
    return made(true, [](float x, float y) { return smooth(1.0f, 0.45f, std::hypot(x, y)); });
}

}  // namespace rac3::nitro_launcher
