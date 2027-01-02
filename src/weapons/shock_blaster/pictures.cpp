// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/shock_blaster/pictures.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace rac3::shock_blaster {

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

// A number from 0 to 1 that is the same for the same point each time.
float grain(int x, int y) {
    const std::uint32_t n = static_cast<std::uint32_t>(x * 374761393 + y * 668265263);
    return static_cast<float>((n ^ n >> 13) * 1274126177u >> 16 & 0xFF) / 255.0f;
}
float grain_at(float x, float y) { return grain(static_cast<int>((x + 1.0f) * 16.0f), static_cast<int>((y + 1.0f) * 16.0f)); }
}  // namespace

std::vector<EffectPicture> own_pictures() {
    constexpr std::array<float, 3> kOrange = {1.0f, 0.45f, 0.05f}, kBlue = {0.1f, 0.45f, 1.0f};
    const auto soft = [](float x, float y) { return smooth(1.0f, 0.0f, std::hypot(x, y)); };
    // Meets itself at both ends.
    const auto wave = [](float x, float y) {
        return smooth(0.5f, 0.0f, std::fabs(y - 0.25f * std::sin(x * 3.1415927f) - 0.12f * std::sin(x * 2.0f * 3.1415927f)));
    };
    const auto star = [&](float x, float y) {
        const float rays = std::max(smooth(0.12f, 0.0f, std::fabs(x)), smooth(0.12f, 0.0f, std::fabs(y)));
        return soft(x, y) * (0.3f + 0.7f * rays) + smooth(0.3f, 0.0f, std::hypot(x, y));
    };
    // Uneven, so that a few of them turned at random look like a fire.
    const auto flame = [&](float x, float y) {
        const float a = std::atan2(y, x);
        return soft(x * 1.2f, y * 1.2f) * (0.8f + 0.2f * std::sin(3.0f * a + 1.0f) * std::cos(5.0f * a));
    };
    std::vector<EffectPicture> all(kArts);
    const auto put = [&](Art which, EffectPicture p) { all[static_cast<std::size_t>(which)] = std::move(p); };
    put(Art::Wave, made(wave));
    put(Art::Lava, made([](float x, float y) { return 0.3f + 0.4f * grain_at(x, y) * grain_at(y, x); }, kOrange));
    put(Art::Halo, made(soft));
    put(Art::Specks, made([](float x, float y) { return grain_at(x, y) > 0.85f ? 0.5f : 0.0f; }));
    put(Art::Soft, made(soft));
    put(Art::Ring, made([](float x, float y) {
        const float r = std::hypot(x, y);
        return smooth(1.0f, 0.9f, r) * smooth(0.72f, 0.9f, r);
    }));
    put(Art::Beam, made([](float x, float y) { return smooth(0.9f, 0.2f, std::fabs(y)) * grain(static_cast<int>((x + 1.0f) * 4.0f), static_cast<int>((y + 1.0f) * 16.0f)); }));
    put(Art::Band, made([](float, float y) { return smooth(1.0f, 0.0f, std::fabs(y)); }));
    put(Art::Star, made(star));
    put(Art::Fire, made(flame, kOrange));
    put(Art::BlueFire, made(flame, kBlue));
    put(Art::Ember, made(flame, kOrange));
    put(Art::Glint, made(star));
    for (int i = 0; i < 4; ++i) {
        put(static_cast<Art>(static_cast<int>(Art::Bolt1) + i), made([i](float x, float y) {
            const float turn = static_cast<float>(i) * 1.7f;
            const auto bolt = [&](float at, float bend) {
                return smooth(0.16f, 0.0f, std::fabs(x - at - bend * (std::sin(y * 4.0f + turn) + 0.5f * std::sin(y * 9.0f - turn))));
            };
            return std::max(bolt(-0.45f, 0.18f), bolt(0.4f, 0.15f)) * smooth(1.0f, 0.8f, std::fabs(y));
        }));
    }
    put(Art::Disc, made([](float x, float y) { return smooth(0.6f, 0.25f, std::hypot(x, y)); }));
    put(Art::Ray, made([](float x, float y) {
        const float wide = smooth(-1.0f, -0.6f, y) * (1.0f - 0.85f * smooth(-0.4f, 1.0f, y));
        return wide <= 0.0f ? 0.0f : smooth(wide, 0.0f, std::fabs(x)) * smooth(-1.0f, -0.4f, y) * smooth(1.0f, -0.4f, y);
    }));
    for (const Art a : {Art::Flare1, Art::Flare2, Art::Flare3}) put(a, made(star));
    put(Art::Lamp, made(soft));
    return all;
}

}  // namespace rac3::shock_blaster
