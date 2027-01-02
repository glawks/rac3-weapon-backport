// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/flux_rifle/pictures.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace rac3::flux_rifle {

namespace {
constexpr float kPi = 3.1415927f;

float smooth(float from, float to, float x) {
    const float t = std::clamp((x - from) / (to - from), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// `value(x, y)`, 0 to 1, with both from -1 to 1: which of 256 steps it has there, and `step` the red, green, blue and
// opacity of each, 0 to 1.
template <class Value, class Step>
EffectPicture made(int side, Value value, Step step) {
    EffectPicture p;
    p.width = p.height = side;
    p.palette.resize(EffectPicture::kPalette);
    for (std::size_t i = 0; i < 256; ++i) {
        std::uint8_t* const colour = &p.palette[EffectPicture::console_order(i) * 4];
        const std::array<float, 4> c = step(static_cast<float>(i) / 255.0f);
        for (std::size_t k = 0; k < 3; ++k) colour[k] = static_cast<std::uint8_t>(std::lround(c[k] * 255.0f));
        colour[3] = static_cast<std::uint8_t>(std::lround(c[3] * 128.0f));
    }
    const auto across = [&](int n) { return (static_cast<float>(n) + 0.5f) * 2.0f / static_cast<float>(side) - 1.0f; };
    for (int y = 0; y < side; ++y) {
        for (int x = 0; x < side; ++x) {
            p.pixels.push_back(static_cast<std::uint8_t>(std::lround(std::clamp(value(across(x), across(y)), 0.0f, 1.0f) * 255.0f)));
        }
    }
    return p;
}

// Light: as bright as it is opaque.
template <class Value>
EffectPicture light(Value value) {
    return made(32, value, [](float l) { return std::array<float, 4>{l, l, l, l}; });
}

// A number from 0 to 1 that is the same for the same point each time.
float grain(float x, float y) {
    const std::uint32_t n = static_cast<std::uint32_t>(static_cast<int>((x + 1.0f) * 16.0f) * 374761393 + static_cast<int>((y + 1.0f) * 16.0f) * 668265263);
    return static_cast<float>((n ^ n >> 13) * 1274126177u >> 16 & 0xFF) / 255.0f;
}
}  // namespace

std::vector<EffectPicture> own_pictures() {
    const auto soft = [](float x, float y) { return smooth(1.0f, 0.0f, std::hypot(x, y)); };
    const auto star = [&](float x, float y) {
        const float rays = std::max(smooth(0.12f, 0.0f, std::fabs(x)), smooth(0.12f, 0.0f, std::fabs(y)));
        return soft(x, y) * (0.3f + 0.7f * rays) + smooth(0.3f, 0.0f, std::hypot(x, y));
    };
    const auto spark = [&](float turn) {
        return [=](float x, float y) {
            const float a = std::atan2(y, x);
            return smooth(1.0f, 0.0f, std::hypot(x, y)) * (0.7f + 0.3f * std::sin(4.0f * a + turn) * std::cos(7.0f * a - turn));
        };
    };
    std::vector<EffectPicture> all(kArts);
    const auto put = [&](Art which, EffectPicture p) { all[static_cast<std::size_t>(which)] = std::move(p); };
    put(Art::Soft, light([](float, float y) { return smooth(1.0f, 0.0f, std::fabs(y)); }));
    put(Art::Wave, light([](float x, float y) {  // meets itself at both ends
        return smooth(0.5f, 0.0f, std::fabs(y - 0.25f * std::sin(x * kPi) - 0.12f * std::sin(x * 2.0f * kPi)));
    }));
    put(Art::Tube, light([](float x, float y) { return 0.35f + 0.35f * std::sin((x + y) * kPi); }));
    put(Art::Lava, light([](float x, float y) { return 0.3f + 0.4f * grain(x, y) * grain(y, x); }));
    put(Art::Bolt, light([](float x, float y) {
        const float bend = 0.18f * (std::sin(y * 4.0f) + 0.5f * std::sin(y * 9.0f));
        return std::max(smooth(0.16f, 0.0f, std::fabs(x + 0.45f - bend)), smooth(0.16f, 0.0f, std::fabs(x - 0.4f - bend))) *
               smooth(1.0f, 0.8f, std::fabs(y));
    }));
    put(Art::Star, light(star));
    put(Art::Spark1, light(spark(1.0f)));
    put(Art::Spark2, light(spark(2.7f)));
    put(Art::Spark3, light(spark(4.1f)));
    put(Art::Glint, light(star));
    put(Art::Ray, light([](float x, float y) {
        const float wide = smooth(-1.0f, -0.6f, y) * (1.0f - 0.85f * smooth(-0.4f, 1.0f, y));
        return wide <= 0.0f ? 0.0f : smooth(wide, 0.0f, std::fabs(x)) * smooth(-1.0f, -0.4f, y) * smooth(1.0f, -0.4f, y);
    }));
    put(Art::Burst, light([&](float x, float y) {
        return soft(x, y) * (0.5f + 0.5f * std::fabs(std::cos(6.0f * std::atan2(y, x))));
    }));
    return all;
}

std::vector<EffectPicture> own_lenses() {
    // The top left quarter of a round window in a dark frame, with lines towards its middle. The steps from half up are
    // the lines, the ones below it the frame.
    EffectPicture scope = made(128, [](float x, float y) {
        const float across = (x + 1.0f) * 0.5f, down = (y + 1.0f) * 0.5f;  // 1, 1 is the middle of the screen
        const float out = std::hypot(1.0f - across, 1.0f - down);
        const bool line = (down > 0.985f && out > 0.12f && out < 0.8f) || (across > 0.985f && out > 0.12f && out < 0.8f) || std::fabs(out - 0.8f) < 0.01f;
        return line ? 1.0f : 0.49f * smooth(0.8f, 0.95f, out);
    }, [](float l) {
        return l > 0.5f ? std::array<float, 4>{0.4f, 1.0f, 0.6f, 1.0f} : std::array<float, 4>{0.05f, 0.06f, 0.06f, std::min(l / 0.49f, 1.0f)};
    });
    // Four arcs.
    EffectPicture mark = made(64, [](float x, float y) {
        const float gap = std::fabs(std::sin(2.0f * std::atan2(y, x)));  // 0 straight up, down and to the sides
        return smooth(0.12f, 0.04f, std::fabs(std::hypot(x, y) - 0.82f)) * smooth(0.25f, 0.4f, gap);
    }, [](float l) { return std::array<float, 4>{1.0f, 1.0f, 1.0f, l}; });
    std::vector<EffectPicture> all;
    all.push_back(std::move(scope)), all.push_back(std::move(mark));
    return all;
}

}  // namespace rac3::flux_rifle
