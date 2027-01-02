// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/infector/infection.hpp"

#include <algorithm>
#include <cmath>

namespace rac3::infector {

namespace {
bool same(Target a, Target b) { return a.slot == b.slot && a.identity == b.identity; }
constexpr int kAgain = 10;  // ticks until one that should be dead is hit once more
}  // namespace

const Infected* Infections::find(Target enemy) const {
    const auto at = std::find_if(m_all.begin(), m_all.end(), [&](const Infected& i) { return same(i.enemy, enemy); });
    return at == m_all.end() ? nullptr : &*at;
}

void Infections::infect(Target enemy, Vec place, int ticks) {
    if (!enemy) return;
    const auto known = std::find_if(m_all.begin(), m_all.end(), [&](const Infected& i) { return same(i.enemy, enemy); });
    if (known != m_all.end()) {
        known->left = ticks;
        return;
    }
    Infected i;
    i.enemy = enemy, i.place = place, i.left = ticks;
    m_all.push_back(i);
}

// The nearest one on its own level, among those that are not infected.
void Infections::choose(Infected& i, const std::vector<Patient>& everyone) const {
    i.prey = {};
    float best = kSight;
    for (const Patient& p : everyone) {
        if (find(p.enemy) != nullptr || std::fabs(p.place.z - i.place.z) > kHeight) continue;
        const float away = std::hypot(p.place.x - i.place.x, p.place.y - i.place.y);
        if (away >= best) continue;
        best = away, i.prey = p.enemy, i.prey_place = p.place;
    }
}

void Infections::step(const Balance& balance, Ward& ward) {
    if (m_all.empty()) return;
    const std::vector<Patient> everyone = ward.everyone();
    for (Infected& i : m_all) {
        Patient now;
        if (!ward.look(i.enemy, now) || !(now.health > 0.0f)) {
            i.enemy = {};
            continue;
        }
        i.place = now.place;
        ++i.age;
        --i.left;
        choose(i, everyone);
        // It counts from the first other enemy it goes for, and while there is only the hero.
        if (i.prey && i.hunt == 0) i.hunt = 1;
        if (i.hunt > 0 || !i.prey) ++i.hunt;
        const auto ticks = [&](int of_60) { return static_cast<float>(m_pace.ticks(of_60)); };
        const bool lonely = !i.prey && static_cast<float>(i.hunt) > m_random.between(ticks(90), ticks(150));
        if (lonely || now.health <= balance.frail || i.dying > 0) {
            if (i.dying++ % kAgain == 0) ward.kill(i.enemy);
            i.left = std::max(i.left, 1);
        } else if (i.age > m_pace.ticks(300)) {
            ward.weaken(i.enemy, now.health - now.most_health * 0.002f);
        }
    }
    m_all.erase(std::remove_if(m_all.begin(), m_all.end(), [](const Infected& i) { return !i.enemy || i.left <= 0; }), m_all.end());
}

}  // namespace rac3::infector
