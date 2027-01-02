// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/qwack_o_ray/pictures.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace rac3::qwack_o_ray {

namespace {
constexpr int kSide = 64;
constexpr float kPi = 3.1415927f;

float smooth(float from, float to, float x) {
    const float t = std::clamp((x - from) / (to - from), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// White, as strong as `value(x, y)` has it, with both from -1 to 1.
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

float glow(float x, float y) { return smooth(1.0f, 0.0f, std::hypot(x, y)); }
float puff(float x, float y) {
    const float a = std::atan2(y, x);
    return smooth(1.0f, 0.0f, std::hypot(x, y) * (1.1f + 0.15f * std::sin(3.0f * a + 1.0f) * std::cos(2.0f * a)));
}
float star(float x, float y, float points) {
    return glow(x, y) * (0.35f + 0.65f * std::pow(std::fabs(std::cos(std::atan2(y, x) * points * 0.5f)), 6.0f)) + smooth(0.3f, 0.0f, std::hypot(x, y));
}
// A quill with barbs, bent by `bend`.
float feather(float x, float y, float bend) {
    const float off = x - bend * (1.0f - y * y), wide = 0.34f * std::sqrt(std::max(0.0f, 1.0f - y * y)) * (1.1f - 0.4f * y);
    const float quill = smooth(0.06f, 0.02f, std::fabs(off)) * smooth(1.0f, 0.9f, std::fabs(y));
    if (wide <= 0.0f || y > 0.75f) return quill;
    return std::max(quill, smooth(wide, wide * 0.8f, std::fabs(off)) * (0.55f + 0.2f * std::sin(18.0f * (y + std::fabs(off)))));
}
}  // namespace

std::vector<EffectPicture> own_pictures() {
    std::vector<EffectPicture> all(kArts);
    const auto put = [&](Art which, EffectPicture p) { all[static_cast<std::size_t>(which)] = std::move(p); };
    // These two meet themselves at their edges.
    put(Art::Tube, made([](float x, float y) { return 0.45f + 0.3f * std::sin(kPi * x + 2.0f * std::sin(kPi * y)) * std::cos(2.0f * kPi * y); }));
    put(Art::Ribbon, made([](float x, float y) { return smooth(1.0f, 0.2f, std::fabs(y)) * (0.7f + 0.3f * std::sin(2.0f * kPi * x)); }));
    put(Art::Core, made([](float, float y) { return smooth(1.0f, 0.0f, std::fabs(y)); }));
    put(Art::Pulse, made([](float x, float y) { return smooth(0.35f, 0.0f, std::fabs(std::hypot(x, y) - 0.65f)); }));
    put(Art::Glow, made(glow));
    put(Art::Star, made([](float x, float y) { return star(x, y, 6.0f); }));
    put(Art::Feather1, made([](float x, float y) { return feather(x, y, 0.15f); }));
    put(Art::Feather2, made([](float x, float y) { return feather(x, y, -0.2f); }));
    put(Art::Sparkle, made([](float x, float y) { return star(x, y, 4.0f); }));
    put(Art::Spark, made([](float x, float y) { return glow(x, y) * 0.7f + smooth(0.35f, 0.1f, std::hypot(x, y)); }));
    put(Art::Fire, made([](float x, float y) {
        const float a = std::atan2(y, x);
        return smooth(1.0f, 0.1f, std::hypot(x, y) * (1.1f + 0.2f * std::sin(4.0f * a) * std::cos(3.0f * a + 1.0f)));
    }));
    put(Art::Puff, made(puff));
    put(Art::Smoke, made([](float x, float y) { return puff(x, y) * 0.6f; }));
    put(Art::Scrap, made([](float x, float y) {
        const float a = std::atan2(y, x), edge = 0.6f + 0.15f * std::sin(3.0f * a) + 0.1f * std::cos(5.0f * a);
        return smooth(edge, edge * 0.8f, std::hypot(x, y)) * 0.8f;
    }));
    put(Art::Shadow, made(glow));
    return all;
}

}  // namespace rac3::qwack_o_ray
