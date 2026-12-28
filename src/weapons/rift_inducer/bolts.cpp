// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/rift_inducer/bolts.hpp"

#include <algorithm>
#include <cstddef>

namespace rac3::rift_inducer {

namespace {
constexpr float kStrikeReach = 4.5f + 0.5f;  // the hole's size, 0.5, counts
constexpr int kChance = 18;                  // one in this many, each tick, for each enemy
constexpr std::size_t kMost = 32;            // RAC3 has as many as it has mobys to spare
constexpr float kPush = 0.5f;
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
        reach_out(b, shape, m_pace.strike, m_random);
        if (b.wait == 0) burst(b, m_random, [&](const Glint& g) { game.spark(g); });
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
            b.colour = kBoltColour;
            b.from = r.position;
            if (!game.aim(target, b.to)) continue;
            b.life = shape.life;
            b.wait = m_pace.strike;
            m_all.push_back(b);
        }
    }
}

}  // namespace rac3::rift_inducer
