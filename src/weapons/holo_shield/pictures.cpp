// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/holo_shield/pictures.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace rac3::holo_shield {

namespace {

float smooth(float from, float to, float x) {
    const float t = std::clamp((x - from) / (to - from), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// `value(x, y)`, 0 to 1, with both from -1 to 1: how bright and how opaque it is there.
template <class Value>
EffectPicture made(Value value, int side = 32) {
    EffectPicture p;
    p.width = p.height = side;
    p.palette.resize(EffectPicture::kPalette);
    for (std::size_t i = 0; i < 256; ++i) {
        std::uint8_t* const colour = &p.palette[EffectPicture::console_order(i) * 4];
        colour[0] = colour[1] = colour[2] = 255;
        colour[3] = static_cast<std::uint8_t>((i * 128 + 127) / 255);
    }
    const auto across = [&](int n) { return (static_cast<float>(n) + 0.5f) * 2.0f / static_cast<float>(side) - 1.0f; };
    for (int y = 0; y < side; ++y) {
        for (int x = 0; x < side; ++x) {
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

// A star of thin rays.
float star(float x, float y, float turn) {
    const float a = std::atan2(y, x) + turn;
    return glow(x, y) * (0.3f + 0.7f * std::pow(std::fabs(std::cos(2.0f * a)), 8.0f)) + smooth(0.3f, 0.0f, std::hypot(x, y));
}
// Arms that wind about the middle.
float swirl(float x, float y, float arms) {
    const float r = std::hypot(x, y);
    return smooth(1.0f, 0.1f, r) * (0.35f + 0.65f * smooth(-0.2f, 1.0f, std::cos(arms * std::atan2(y, x) + 7.0f * r)));
}

// How bright (not opaque) a picture is at `u`, `v`, and nothing outside it.
float light(const EffectPicture& p, float u, float v) {
    const float x = u * static_cast<float>(p.width) - 0.5f, y = v * static_cast<float>(p.height) - 0.5f;
    const int left = static_cast<int>(std::floor(x)), top = static_cast<int>(std::floor(y));
    const auto at = [&](int px, int py) {
        if (px < 0 || py < 0 || px >= p.width || py >= p.height) return 0.0f;
        const std::uint8_t index = p.pixels[static_cast<std::size_t>(py * p.width + px)];
        const std::uint8_t* const c = &p.palette[EffectPicture::console_order(index) * 4];
        return static_cast<float>(c[0] + c[1] + c[2]) / 765.0f;
    };
    const float across = x - static_cast<float>(left), down = y - static_cast<float>(top);
    const float upper = at(left, top) + (at(left + 1, top) - at(left, top)) * across;
    const float lower = at(left, top + 1) + (at(left + 1, top + 1) - at(left, top + 1)) * across;
    return upper + (lower - upper) * down;
}

// holo_masked_strip's two passes in one: as opaque as `mask` and as bright as `lit`, turned and zoomed, is there.
EffectPicture product(const EffectPicture& mask, const EffectPicture& lit, float zoom, float turn, int side) {
    const float c = std::cos(turn), s = std::sin(turn);
    return made([&](float x, float y) {
        const float px = x * 0.5f, py = y * 0.5f;
        return mask.opacity(px + 0.5f, py + 0.5f) * light(lit, (px * c - py * s) / zoom + 0.5f, (py * c + px * s) / zoom + 0.5f);
    }, side);
}
}  // namespace

std::vector<EffectPicture> walls(const EffectPicture& old_mask, const EffectPicture& old_light, const EffectPicture& new_both) {
    std::vector<EffectPicture> all;
    for (const WallKind& kind : {kOldWall, kNewWall}) {
        const bool old = kind.first == kOldWall.first;
        for (std::size_t i = 0; i < kind.turns; ++i) {
            const float turn = static_cast<float>(i) * 2.0f * 3.1415927f / static_cast<float>(kind.turns);
            all.push_back(product(old ? old_mask : new_both, old ? old_light : new_both, kind.zoom, turn, 64));
        }
    }
    return all;
}

std::vector<EffectPicture> own_pictures() {
    std::vector<EffectPicture> all(kFirstWall);
    const auto put = [&](Art which, EffectPicture p) { all[static_cast<std::size_t>(which)] = std::move(p); };
    put(Art::MarkFirst, made([](float x, float y) { return rim(x, y, 0.75f, 1.0f); }));
    put(Art::MarkSecond, made([](float x, float y) {
        return rim(x, y, 0.2f, 0.65f) * (std::fabs(std::cos(2.0f * std::atan2(y, x))) > 0.35f ? 0.6f : 0.0f);
    }));
    put(Art::Disc, made([](float x, float y) { return smooth(1.0f, 0.4f, std::hypot(x, y * 1.2f)); }));
    put(Art::Edge, made([](float x, float y) { return rim(x, y, 0.78f, 1.0f) + 0.1f * smooth(0.95f, 0.85f, std::hypot(x, y)); }));
    put(Art::Glow, made(glow));
    put(Art::Ring, made([](float x, float y) { return 0.7f * rim(x, y, 0.8f, 0.96f) * (0.8f + 0.2f * std::sin(5.0f * std::atan2(y, x))); }, 64));
    put(Art::Rays, made([](float x, float y) { return 0.5f * rim(x, y, 0.3f, 1.0f) * (0.6f + 0.4f * std::cos(17.0f * std::atan2(y, x))); }));
    put(Art::Band, made([](float, float y) { return smooth(1.0f, 0.1f, std::fabs(y)); }));
    put(Art::Heart, made([](float x, float y) { return 0.7f * glow(x, y); }));
    put(Art::Jag, made([](float x, float y) {
        return smooth(0.16f, 0.03f, std::fabs(y - 0.25f * std::sin(5.0f * x) - 0.12f * std::sin(17.0f * x))) * smooth(1.0f, 0.7f, std::fabs(x));
    }));
    put(Art::Star, made([](float x, float y) { return star(x, y, 0.0f); }));
    put(Art::Fire, made([](float x, float y) { return 0.5f * glow(x, y) * (0.6f + 0.4f * std::cos(3.0f * std::atan2(y, x) + 4.0f * x)); }));
    put(Art::Swirl, made([](float x, float y) { return swirl(x, y, 5.0f) + smooth(0.35f, 0.1f, std::hypot(x, y)); }));
    put(Art::Hoop, made([](float x, float y) { return 0.4f * rim(x, y, 0.84f, 0.96f); }, 64));
    put(Art::Beam, made([](float x, float y) { return 0.5f * smooth(0.9f, 0.0f, std::fabs(y) / (0.3f + 0.35f * (x + 1.0f))) * smooth(1.0f, 0.8f, x); }));
    put(Art::Core, made([](float x, float y) { return smooth(0.5f, 0.0f, std::fabs(y) / (0.2f + 0.4f * (x + 1.0f))) * smooth(-1.0f, 0.8f, x) * smooth(1.0f, 0.9f, x); }));
    put(Art::Puff, made([](float x, float y) { return 0.5f * glow(x, y); }));
    put(Art::Spark, made([](float x, float y) { return glow(x, y) + smooth(0.35f, 0.1f, std::hypot(x, y)); }));
    put(Art::Ember, made(glow));
    put(Art::Twinkle, made([](float x, float y) { return star(x, y, 0.0f); }));
    const EffectPicture mask = made([](float x, float y) { return smooth(0.85f, 0.45f, std::hypot(x, y) * (1.0f + 0.07f * std::cos(13.0f * std::atan2(y, x)))); });
    const EffectPicture wind = made([](float x, float y) { return swirl(x, y, 2.0f); }, 64);
    // Their light is in their colours, which made() leaves white: taken from how opaque they are instead.
    const auto lit = [](EffectPicture p, float most) {
        for (std::size_t i = 0; i < 256; ++i) {
            std::uint8_t* const c = &p.palette[i * 4];
            c[0] = c[1] = c[2] = static_cast<std::uint8_t>(static_cast<float>(c[3]) / 128.0f * most * 255.0f);
        }
        return p;
    };
    for (EffectPicture& p : walls(mask, lit(made([](float x, float y) { return swirl(x, y, 9.0f); }), 0.4f), lit(wind, 1.0f))) all.push_back(std::move(p));
    return all;
}

}  // namespace rac3::holo_shield
