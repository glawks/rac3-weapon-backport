// SPDX-License-Identifier: GPL-3.0-or-later
// The hits of one tick, as moby_hit_damage takes them: the strongest one on each victim counts, and a hit does
// nothing when the last one by the same attacker is too short ago, but counts as the last one then. No engine calls.
#pragma once

#include <algorithm>
#include <cstdint>
#include <vector>

#include "shared/damage.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"

namespace rac3 {

inline bool same(Target a, Target b) { return a.slot == b.slot && a.identity == b.identity; }

class RepeatHits {
public:
    // `forgets`: the ticks without a hit after which one counts again.
    explicit RepeatHits(int forgets) : m_forgets(forgets) {}

    void add(const Body& victim, float damage, Vec from, Vec push) {
        const auto known = std::find_if(m_hits.begin(), m_hits.end(), [&](const Hit& h) { return h.victim.slot == victim.slot; });
        if (known == m_hits.end()) {
            m_hits.push_back({victim, damage, from, push});
        } else if (damage > known->damage) {
            *known = {victim, damage, from, push};
        }
    }

    // At the start of each tick's post().
    void age() {
        for (Hurt& h : m_hurt) ++h.ticks;
        m_hurt.erase(std::remove_if(m_hurt.begin(), m_hurt.end(), [](const Hurt& h) { return h.ticks > 60; }), m_hurt.end());
    }

    // `identity(slot)` tells who it is, and `hurt(victim, damage, from, push)` does it.
    template <class Identity, class Hurts>
    void post(Identity identity, Hurts hurt) {
        for (const Hit& h : m_hits) {
            const Target who = {h.victim.slot, identity(h.victim.slot)};
            const auto known = std::find_if(m_hurt.begin(), m_hurt.end(), [&](const Hurt& k) { return same(k.who, who); });
            bool counts = true;
            if (known == m_hurt.end()) {
                m_hurt.push_back({who, 0});
            } else {
                counts = known->ticks >= m_forgets;
                known->ticks = 0;
            }
            if (counts) hurt(h.victim, h.damage, h.from, h.push);
        }
        m_hits.clear();
    }

    void clear() {
        m_hurt.clear();
        m_hits.clear();
    }

private:
    struct Hurt {
        Target who;
        int ticks = 0;  // since the last hit
    };
    struct Hit {
        Body victim;
        float damage;
        Vec from, push;
    };
    int m_forgets;
    std::vector<Hurt> m_hurt;
    std::vector<Hit> m_hits;
};

}  // namespace rac3
