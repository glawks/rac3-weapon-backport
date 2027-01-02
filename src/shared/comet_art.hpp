// SPDX-License-Identifier: GPL-3.0-or-later
// RAC3's comet, which the Suck Cannon's V5 shoots and agents of V2 to V4 end as: agent_comet_update and comet_end_fx
// (src/levels/shared/weapons/weapon_upgrade_fx_draw.c in rac3-decomp). No engine calls here.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/blast.hpp"
#include "shared/quad_art.hpp"
#include "shared/random.hpp"
#include "shared/vec.hpp"

namespace rac3 {

template <class Art>
class CometArt : public QuadArt<Art> {
protected:
    using Base = QuadArt<Art>;
    struct Pictures {
        Art smoke, glow, spark;
    };
    struct Sprite {
        Art art;
        std::uint32_t colour;
        int life;  // ticks of this disc
        float opacity, opacity_end;
        float size, size_end;
        float spin = 1.0f;
        float gravity = 0.0f;
        bool covers = false;
    };

    CometArt(std::size_t most, Pictures pictures, bool pal, std::uint32_t seed)
        : Base(most), m_random(seed), m_pictures(pictures), m_pal(pal) {}

    float any_angle() { return m_random.between(-Base::kPi, Base::kPi); }
    Vec jitter(float by) {
        const float x = m_random.between(-by, by), y = m_random.between(-by, by), z = m_random.between(-by, by);
        return {x, y, z};
    }
    void sprite_mote(Vec at, Vec velocity, const Sprite& s) {
        typename Base::Mote m;
        m.at = at, m.velocity = velocity;
        m.art = s.art, m.colour = s.colour;
        m.life = std::max(1, s.life);
        m.opacity = s.opacity, m.opacity_end = s.opacity_end;
        m.size = s.size, m.size_end = s.size_end;
        m.angle = any_angle(), m.spin = s.spin * Base::kSpin;
        m.gravity = s.gravity;
        m.smoke = s.covers;
        this->m_motes.push_back(m);
    }

    // At the start of a tick, with begin().
    void age_comets() {
        for (Afterglow& a : m_afterglows) --a.left;
        m_afterglows.erase(std::remove_if(m_afterglows.begin(), m_afterglows.end(), [](const Afterglow& a) { return a.left <= 0; }), m_afterglows.end());
    }
    void clear_comets() { m_afterglows.clear(); }

    // agent_comet_update's smoke, and the glow of its tail.
    void comet(Vec at, const std::array<Vec, 3>& trail) {
        const auto puffs = [&](int count, std::uint32_t colour, int life, float opacity, float size, int spins) {
            for (int i = 0; i < count; ++i) {
                const auto spin = static_cast<float>(m_random.whole(0, spins - 1));
                sprite_mote(at, {}, {m_pictures.smoke, colour, life, opacity, 0.0f, size, size * 0.9f, m_random.coin() ? spin : -spin, 0.0f, true});
            }
        };
        puffs(4, 0x204080, m_pal ? 4 : 5, 48.0f, 1.0f, 5);
        puffs(3, 0x4080FF, 2, 64.0f, 0.75f, 3);
        puffs(2, 0xFFFFFF, 2, 96.0f, 0.5f, 3);
        this->ribbon({trail[0], 0.25f, 0x7F4080FF, 0.5f}, {trail[1], 0.18f, 0x504080FF, 0.5f}, m_pictures.glow, Quad::Blend::Add);
        this->ribbon({trail[1], 0.18f, 0x504080FF, 0.5f}, {trail[2], 0.05f, 0x00204080, 0.5f}, m_pictures.glow, Quad::Blend::Add);
        const auto shine = static_cast<std::uint32_t>(m_random.whole(0x3F, 0x7F));
        this->sprite(at, m_pictures.glow, shine << 24 | 0x4080FF, 0.45f, 0.1f, any_angle());
        this->sprite(at, m_pictures.glow, 0x7FFFFFFF, 0.18f, 0.12f, 0.0f);
        if (m_random.whole(0, 9) == 0) {
            const float x = m_random.between(-0.025f, 0.025f), y = m_random.between(-0.025f, 0.025f), z = m_random.between(0.0f, 0.025f);
            const float size = m_random.between(0.024f, 0.14f);
            sprite_mote(at + jitter(0.15f), unit(Vec{x, y, z}) * 0.05f, {m_pictures.spark, 0x80C0FF, spark_life(), 77.0f, 77.0f, size, 0.0f, 0.0f});
        }
    }

    void comet_ends(Vec at, Vec normal, Blasts& blasts) {
        Blast b;
        b.at = at;
        b.sparks = b.sparks2 = b.sparks3 = b.smoke = b.glares = 10, b.debris = 1;
        b.dome = true;
        b.scale = 0.9f;
        blasts.add(b, this->m_eye.at);
        for (int i = 0; i < 6; ++i) {
            const Vec way = unit(normal * m_random.between(0.1666667f, 0.3333333f) + jitter(0.15f)) * m_random.between(0.0333333f, 0.1f);
            const float size = m_random.between(0.024f, 0.14f);
            sprite_mote(at, way, {m_pictures.spark, 0x80C0FF, spark_life(), 77.0f, 77.0f, size, 0.0f, 0.0f, 0.002f});
        }
        m_afterglows.push_back({at, m_pal ? 12 : 15});
    }

    // comet_end_fx's glow, for a moment where a comet ended.
    void afterglows() {
        for (const Afterglow& a : m_afterglows) {
            for (const auto& [part, low, high] : {std::array{1.0f, 63.0f, 95.0f}, std::array{0.75f, 79.0f, 111.0f}, std::array{0.5f, 95.0f, 127.0f}}) {
                const float size = m_random.between(0.75f, 1.2f) * part;
                this->sprite(a.at, m_pictures.glow, with_strength(0x103080, m_random.between(low, high)), size, 0.1f, any_angle());
            }
        }
    }

    Random m_random;

private:
    struct Afterglow {
        Vec at;
        int left;
    };
    int spark_life() const { return m_pal ? 33 : 40; }

    Pictures m_pictures;
    bool m_pal;
    std::vector<Afterglow> m_afterglows;
};

}  // namespace rac3
