// SPDX-License-Identifier: GPL-3.0-or-later
#include "shared/enemy_fades.hpp"

#include <algorithm>
#include <utility>

namespace rac3 {

bool EnemyFades::has(Target enemy) const {
    return std::any_of(m_all.begin(), m_all.end(), [&](const Fading& f) {
        return f.enemy.slot == enemy.slot && f.enemy.identity == enemy.identity;
    });
}

bool EnemyFades::start(Fading fading) {
    if (full() || has(fading.enemy) || !m_enemies.hold(fading.enemy)) return false;
    // Should this one have come back within the ticks after its last end.
    m_gone.erase(std::remove_if(m_gone.begin(), m_gone.end(),
                                [&](const Gone& g) { return g.enemy.slot == fading.enemy.slot; }),
                 m_gone.end());
    fading.left = 1.0f;
    m_all.push_back(std::move(fading));
    return true;
}

void EnemyFades::tick(float seconds) {
    std::vector<Gone> gone;
    for (Gone g : m_gone) {
        if (--g.ticks > 0) {
            gone.push_back(g);
        } else {
            m_enemies.settle(g.enemy);
        }
    }
    std::vector<Fading> kept;
    for (Fading& f : m_all) {
        if (!m_enemies.held(f.enemy)) continue;
        f.left -= seconds;
        if (f.left > seconds * 0.5f) {
            m_enemies.tint(f.enemy, f.tint, f.left);
            kept.push_back(std::move(f));
        } else {
            m_enemies.tint(f.enemy, f.tint, 0.0f);
            m_enemies.finish(f.enemy);
            gone.push_back({f.enemy, kSettleTicks});
        }
    }
    m_all = std::move(kept);
    m_gone = std::move(gone);
}

void EnemyFades::clear() {
    m_all.clear();
    m_gone.clear();
}

}  // namespace rac3
