// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/suck_cannon/pictures.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace rac3::suck_cannon {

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

float glow(float x, float y) { return smooth(1.0f, 0.0f, std::hypot(x, y)); }

// A rough stone, lit from above.
float rock(float x, float y, float turn) {
    const float a = std::atan2(y, x) + turn, edge = 0.68f + 0.12f * std::sin(3.0f * a) + 0.07f * std::cos(5.0f * a + turn);
    return std::hypot(x, y) < edge ? 0.55f - 0.3f * y + 0.1f * std::sin(7.0f * x + 5.0f * y + turn) : 0.0f;
}
}  // namespace

std::vector<EffectPicture> own_pictures() {
    std::vector<EffectPicture> all(kArts);
    const auto put = [&](Art which, EffectPicture p) { all[static_cast<std::size_t>(which)] = std::move(p); };
    // These two meet themselves at their edges.
    constexpr float kPi = 3.1415927f;
    put(Art::Tube, made([](float x, float y) { return 0.55f + 0.25f * std::sin(2.0f * kPi * x + 2.0f * std::sin(kPi * y)) * std::cos(2.0f * kPi * y); }));
    put(Art::Arc, made([](float x, float y) { return smooth(1.0f, 0.2f, std::fabs(y)) * smooth(-1.0f, 0.3f, x); }));
    put(Art::Glow, made(glow));
    // Uneven, so that some of them turned at random do not look like discs.
    put(Art::Smoke, made([](float x, float y) {
        const float a = std::atan2(y, x);
        return smooth(1.0f, 0.0f, std::hypot(x, y) * (1.1f + 0.15f * std::sin(3.0f * a + 1.0f) * std::cos(2.0f * a))) * 0.6f;
    }));
    put(Art::Fire, made([](float x, float y) {
        const float a = std::atan2(y, x);
        return smooth(1.0f, 0.1f, std::hypot(x, y) * (1.1f + 0.2f * std::sin(4.0f * a) * std::cos(3.0f * a + 1.0f)));
    }));
    put(Art::Spark, made([](float x, float y) { return glow(x, y) + smooth(0.35f, 0.1f, std::hypot(x, y)); }));
    put(Art::Ember, made(glow));
    put(Art::Glint, made([](float x, float y) { return glow(x, y) * 0.6f + glow(x, y * 8.0f) * 0.7f + glow(x * 8.0f, y) * 0.7f; }));
    put(Art::Burst, made([](float x, float y) {
        return glow(x, y) * (0.5f + 0.5f * std::fabs(std::sin(7.0f * std::atan2(y, x)))) + smooth(0.3f, 0.0f, std::hypot(x, y));
    }));
    put(Art::Chip, made([](float x, float y) { return rock(x, y, 0.0f); }));
    put(Art::Rock1, made([](float x, float y) { return rock(x, y, 1.0f); }));
    put(Art::Rock2, made([](float x, float y) { return rock(x, y, 2.3f); }));
    put(Art::Rock3, made([](float x, float y) { return rock(x, y, 4.1f); }));
    return all;
}

}  // namespace rac3::suck_cannon
