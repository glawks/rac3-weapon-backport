// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/agents_of_doom/pictures.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace rac3::agents_of_doom {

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

float glow(float x, float y) { return smooth(1.0f, 0.0f, std::hypot(x, y)); }

// Uneven, so that some of them turned at random do not look like discs.
float cloud(float x, float y, float turn) {
    const float a = std::atan2(y, x) + turn;
    return smooth(1.0f, 0.0f, std::hypot(x, y) * (1.1f + 0.2f * std::sin(3.0f * a + 1.0f) * std::cos(2.0f * a)));
}

// A star of thin rays.
float star(float x, float y, float turn) {
    const float a = std::atan2(y, x) + turn;
    return glow(x, y) * (0.3f + 0.7f * std::pow(std::fabs(std::cos(2.0f * a)), 8.0f)) + smooth(0.3f, 0.0f, std::hypot(x, y));
}
}  // namespace

std::vector<EffectPicture> own_pictures() {
    std::vector<EffectPicture> all(kArts);
    const auto put = [&](Art which, EffectPicture p) { all[static_cast<std::size_t>(which)] = std::move(p); };
    constexpr float kPi = 3.1415927f;
    put(Art::MarkFirst, made([](float x, float y) { return rim(x, y, 0.75f, 1.0f); }));
    put(Art::MarkSecond, made([](float x, float y) {
        return rim(x, y, 0.45f, 0.7f) * (std::fabs(std::cos(2.0f * std::atan2(y, x))) > 0.35f ? 1.0f : 0.0f);
    }));
    put(Art::Glow, made(glow));
    put(Art::Ball, made([](float x, float y) { return glow(x, y) * (0.6f + 0.4f * std::cos(3.0f * std::atan2(y, x))) + smooth(0.5f, 0.0f, std::hypot(x, y)); }));
    put(Art::Spike, made([](float x, float y) { return star(x, y, 0.0f); }));
    put(Art::Tracer, made([](float x, float y) { return smooth(1.0f, 0.0f, std::fabs(y)) * smooth(-1.0f, 0.7f, x) * smooth(1.0f, 0.8f, x); }));
    put(Art::Missile, made(glow));
    put(Art::Band, made([](float, float y) { return smooth(1.0f, 0.1f, std::fabs(y)); }));
    put(Art::Ring, made([](float x, float y) { return smooth(0.6f, 0.0f, std::fabs(y)) * (0.8f + 0.2f * std::sin(2.0f * kPi * x)); }));
    // Meets itself at its edges.
    put(Art::Column, made([](float x, float y) { return 0.55f + 0.3f * std::sin(2.0f * kPi * x + 2.0f * std::sin(kPi * y)) * std::cos(2.0f * kPi * y); }));
    put(Art::Fire, made([](float x, float y) { return cloud(x, y, 0.5f); }));
    put(Art::Smoke, made([](float x, float y) { return cloud(x, y, 0.0f) * 0.7f; }));
    put(Art::Spark, made([](float x, float y) { return glow(x, y) + smooth(0.35f, 0.1f, std::hypot(x, y)); }));
    put(Art::Ember, made(glow));
    put(Art::Star1, made([](float x, float y) { return star(x, y, 0.0f); }));
    put(Art::Star2, made([](float x, float y) { return star(x, y, 0.4f); }));
    put(Art::Star3, made([](float x, float y) { return star(x, y, 0.8f); }));
    put(Art::Star4, made([](float x, float y) { return star(x, y, 1.2f); }));
    put(Art::Shadow, made([](float x, float y) { return smooth(1.0f, 0.45f, std::hypot(x, y)); }));
    return all;
}

}  // namespace rac3::agents_of_doom
