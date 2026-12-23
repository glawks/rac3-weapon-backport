// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/rift_inducer/bolts.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace rac3::rift_inducer {

namespace {
constexpr float kPi = 3.1415927f;
constexpr float kStrikeReach = 4.5f + 0.5f;  // the hole's size, 0.5, counts
constexpr int kChance = 18;                  // one in this many, each tick, for each enemy
constexpr std::size_t kMost = 32;            // RAC3 has as many as it has mobys to spare
constexpr float kPush = 0.5f;

float wrapped(float angle) { return std::remainder(angle, 2.0f * kPi); }
}  // namespace

void Bolts::tick(const std::vector<Rift>& rifts, bool ripper, float damage, const BoltShape& shape, Struck& game) {
    std::size_t kept = 0;
    for (std::size_t i = 0; i < m_all.size(); ++i) {
        Bolt b = m_all[i];
        if (--b.life <= 0) continue;
        // With its hole gone it stays where it was. RAC3's then starts at the hero.
        const auto rift = std::find_if(rifts.begin(), rifts.end(), [&](const Rift& r) { return r.id == b.rift; });
        if (rift != rifts.end()) b.from = rift->position;
        if (b.target && !game.aim(b.target, b.to)) b.target = {};
        if (b.wait > 0 && --b.wait == 0 && b.target) {
            game.strike(b.target, b.from, unit(b.to - b.from) * kPush, damage * kBoltShare);
        }
        reach_out(b, shape);
        if (b.wait == 0) burst(b, game);
        m_all[kept++] = b;
    }
    m_all.resize(kept);

    if (!ripper) return;
    for (const Rift& r : rifts) {
        if (r.state != Rift::State::Open) continue;
        for (const Target target : game.strikeable(r.position, kStrikeReach)) {
            if (m_random.whole(0, kChance - 1) != 0 || m_all.size() >= kMost) continue;
            Bolt b;
            b.target = target;
            b.rift = r.id;
            b.from = r.position;
            if (!game.aim(target, b.to)) continue;
            b.life = shape.life;
            b.wait = m_pace.strike;
            m_all.push_back(b);
        }
    }
}

// It gets to its target as it hits.
void Bolts::reach_out(Bolt& b, const BoltShape& shape) {
    const float distance = length(b.to - b.from);
    const float to_go = static_cast<float>(b.wait) / static_cast<float>(m_pace.strike);
    const float step = (distance + (0.01f - distance) * to_go) / 10.0f;
    b.bow = wrapped(b.bow + shape.bow_turn * kPi / 180.0f);
    b.wave = wrapped(b.wave - shape.wave_back);
    b.swell = wrapped(b.swell + shape.swell_turn);
    for (std::size_t i = 0; i < b.first.size(); ++i) {
        const auto n = static_cast<float>(i);
        const bool end = i == 0 || i + 1 == b.first.size();
        b.first[i] = {step * n, 0.0f,
                      end ? 0.0f : shape.bow * std::sin(b.bow + n * kPi / 5.0f) + m_random.either_way(0.0f, shape.noise_max)};
    }
    for (std::size_t i = 0; i + 1 < b.second.size(); ++i) {
        const auto n = static_cast<float>(i);
        const float angle = b.wave + n * shape.wave_step;
        const float height = shape.wave * std::sin(b.swell + n * shape.swell_step);
        b.second[i] = {step * n, shape.wave_side * std::cos(angle),
                       height * std::sin(angle) + m_random.either_way(shape.noise_min, shape.noise_max)};
    }
}

// Once it has hit, every tick until it is over.
void Bolts::burst(const Bolt& b, Struck& game) {
    const auto spin = [this](int most) {
        const int turn = m_random.whole(1, most);
        return m_random.coin() ? -turn : turn;
    };
    for (int i = 0; i < 5; ++i) {
        const float speed = m_random.between(1.0f, 6.0f), yaw = m_random.between(-kPi, kPi), pitch = m_random.between(-kPi, kPi);
        Glint g;
        g.at = b.to;
        g.velocity = Vec{std::cos(yaw) * std::cos(pitch), std::sin(yaw) * std::cos(pitch), std::sin(pitch)} * speed;
        g.ticks = 15;
        g.spin = spin(4);
        g.size_end = m_random.between(0.4f, 0.8f);
        g.size = g.size_end * 0.3f;
        g.opacity = 0x7F;
        g.colour = kBoltColour;
        game.spark(g);
        g.spin = -g.spin;
        g.size *= 0.5f;
        g.size_end *= 0.5f;
        g.opacity = 0x30;
        g.colour = 0x7F7F7F;
        game.spark(g);
    }
    Glint g;
    g.at = b.to;
    g.ticks = 12;
    g.spin = spin(8);
    g.size_end = m_random.between(0.15f, 3.0f);
    g.size = g.size_end * 0.1f;
    g.opacity = 0x7F;
    g.colour = kBoltColour;
    game.spark(g);
}

}  // namespace rac3::rift_inducer
