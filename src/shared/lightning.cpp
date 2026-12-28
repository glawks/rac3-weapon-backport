// SPDX-License-Identifier: GPL-3.0-or-later
#include "shared/lightning.hpp"

#include <cmath>
#include <cstddef>

namespace rac3 {

namespace {
constexpr float kPi = 3.1415927f;

float wrapped(float angle) { return std::remainder(angle, 2.0f * kPi); }
}  // namespace

void reach_out(Lightning& b, const BoltShape& shape, int strike, Random& random) {
    const float distance = length(b.to - b.from);
    const float to_go = static_cast<float>(b.wait) / static_cast<float>(strike);
    const float step = (distance + (0.01f - distance) * to_go) / 10.0f;
    b.bow = wrapped(b.bow + shape.bow_turn * kPi / 180.0f);
    b.wave = wrapped(b.wave - shape.wave_back);
    b.swell = wrapped(b.swell + shape.swell_turn);
    for (std::size_t i = 0; i < b.first.size(); ++i) {
        const auto n = static_cast<float>(i);
        const bool end = i == 0 || i + 1 == b.first.size();
        b.first[i] = {step * n, 0.0f,
                      end ? 0.0f : shape.bow * std::sin(b.bow + n * kPi / 5.0f) + random.either_way(0.0f, shape.noise_max)};
    }
    for (std::size_t i = 0; i + 1 < b.second.size(); ++i) {
        const auto n = static_cast<float>(i);
        const float angle = b.wave + n * shape.wave_step;
        const float height = shape.wave * std::sin(b.swell + n * shape.swell_step);
        b.second[i] = {step * n, shape.wave_side * std::cos(angle),
                       height * std::sin(angle) + random.either_way(shape.noise_min, shape.noise_max)};
    }
}

void burst(const Lightning& b, Random& random, const std::function<void(const Glint&)>& spark) {
    const auto spin = [&](int most) {
        const int turn = random.whole(1, most);
        return random.coin() ? -turn : turn;
    };
    for (int i = 0; i < 5; ++i) {
        const float speed = random.between(1.0f, 6.0f), yaw = random.between(-kPi, kPi), pitch = random.between(-kPi, kPi);
        Glint g;
        g.at = b.to;
        g.velocity = Vec{std::cos(yaw) * std::cos(pitch), std::sin(yaw) * std::cos(pitch), std::sin(pitch)} * speed;
        g.ticks = 15;
        g.spin = spin(4);
        g.size_end = random.between(0.4f, 0.8f);
        g.size = g.size_end * 0.3f;
        g.opacity = 0x7F;
        g.colour = b.colour;
        spark(g);
        g.spin = -g.spin;
        g.size *= 0.5f;
        g.size_end *= 0.5f;
        g.opacity = 0x30;
        g.colour = 0x7F7F7F;
        spark(g);
    }
    Glint g;
    g.at = b.to;
    g.ticks = 12;
    g.spin = spin(8);
    g.size_end = random.between(0.15f, 3.0f);
    g.size = g.size_end * 0.1f;
    g.opacity = 0x7F;
    g.colour = b.colour;
    spark(g);
}

}  // namespace rac3
