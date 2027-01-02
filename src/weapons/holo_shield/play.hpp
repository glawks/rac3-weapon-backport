// SPDX-License-Identifier: GPL-3.0-or-later
// The Holo Shield Glove in the running game: where its shields come down, whom they stop and hurt there, the glove in
// hand, and how all of it looks and sounds.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "shared/blast.hpp"
#include "shared/game_function.hpp"
#include "shared/game_quads.hpp"
#include "shared/landing.hpp"
#include "shared/lightning_art.hpp"
#include "shared/session.hpp"
#include "shared/shapes.hpp"
#include "shared/sounds.hpp"
#include "shared/weapon.hpp"
#include "weapons/holo_shield/assets.hpp"
#include "weapons/holo_shield/barrier.hpp"
#include "weapons/holo_shield/holo_shield.hpp"
#include "weapons/holo_shield/looks.hpp"
#include "weapons/holo_shield/shields.hpp"

namespace rac3::holo_shield {

class Play final : public Game, public Field, public Weapon {
public:
    explicit Play(Session& session)
        : m_session(session), m_pace{session.pal()}, m_thrower(m_pace), m_shields(m_pace), m_barrier(session), m_looks(m_pace),
          m_blasts(session.particles), m_quads(session.mod), m_bolt_art(session.mod, "the Holo Shield Glove's lightning"),
          m_stats(player_stats_address(session.mod.version())),
          // cancel_hero_item_animation.
          m_stop_pose(find_function<StopPose>(session.mod, "func_L00_002AF7D0", "func_L00_002AF848", "L00_002AF6C0")) {}

    // Registers it with the framework, drawn and heard with `assets`. Returns ORW_OK or ORW_E_*.
    std::int32_t add(BalanceMode mode, const Assets& assets) {
        m_balance = &balance(mode);
        m_scale = assets.shield.scale;
        m_bodies = std::make_unique<Shapes>(assets.shield.mesh);
        for (const Sound& s : assets.sounds) m_sounds.add(m_session.mod, s.files, s.range);
        if (!m_quads.use(assets.pictures)) {
            m_session.mod.info("Holo Shield Glove effects: RAC3's pictures are too large, so this mod's own are used");
            if (!m_quads.use(own_pictures())) m_session.mod.error("the Holo Shield Glove's effects will not be seen: there is no room for their pictures");
        }
        if (!m_session.gate.updates || !m_session.gate.hits) {
            m_session.mod.error("the Holo Shield Glove's shields will stop nothing: OpenRAC's calls around the enemies' updates are "
                                "not to be had, perhaps because another mod has them");
        }
        return register_weapon(*m_session.framework, mode, assets, *this, m_thrower, m_weapon);
    }

    // ---- for the trigger ----

    bool playing() override { return m_session.playing(); }

    void hide_stock_targeting() override { m_session.hero.hold_lancer_targeting(); }
    // As RAC2's Bomb Glove, which is thrown from like RAC3's. Without that row he holds and swings it as a gun.
    void hold_as_a_glove() override {
        constexpr int kOwn = 33, kBombGlove = 12;  // the item the framework's weapons are, and the glove's
        const openrac::Mod& mod = m_session.mod;
        const bool like = m_session.hero.hold_like(mod.weapon_record(kOwn), mod.weapon_record(kBombGlove));
        if (!like && !m_told) m_told = true, mod.info("Holo Shield Glove: held as a gun, as the Bomb Glove's movements were not found");
    }
    void hold_firing_pose() override { m_session.hero.hold_firing_pose(); }
    bool may_fire() override { return m_session.hero.may_fire(); }
    bool aiming() override { return m_session.hero.in_first_person(); }
    bool hand(Vec& from) override {
        Vec along;
        return m_session.hero.muzzle(kPalm, from, along);
    }
    Vec place() override { return m_session.hero.position(); }
    Vec aim() override { return m_session.hero.aim(); }
    std::size_t out() override { return m_shields.out(); }

    bool show_landing(Vec from, Vec velocity, float gravity) override {
        m_glows = true;
        m_marked = find_landing(
            from, velocity, gravity, m_session.view.eye,
            [&](Vec a, Vec b, Contact& contact) { return m_session.world.shot(a, b, contact); }, m_mark, m_mark_normal);
        return !m_marked || stands_on(m_mark_normal);
    }
    void swing() override { m_session.start_firing_pose(); }
    void stop_swinging() override {
        if (m_stop_pose != nullptr) m_stop_pose();
    }
    bool spend() override { return m_session.framework->shoot(m_weapon) == ORW_OK; }
    void throw_shield(Vec from, Vec velocity) override { m_shields.throw_one(from, velocity, master(), *m_balance); }
    void sound(Sign sign, Vec from) override {
        play(sign == Sign::Empty ? Clip::Empty : sign == Sign::Throw ? Clip::Throw : Clip::Refused, from);
    }

    // ---- for the shields ----

    bool meets(Vec from, Vec to, Contact& contact) override { return m_session.world.shot(from, to, contact); }

    const std::vector<Foe>& foes() override {
        if (m_looked) return m_foes;
        m_looked = true;
        m_foes.clear();
        for (const Candidate& c : m_session.world.enemies()) {
            const std::uint32_t at = m_session.world.address(c.target.slot);
            if (at == 0 || m_session.world.still(at)) continue;
            m_foes.push_back({c.target, m_session.world.pose(at).place, c.aim, m_session.world.vec(at) * (1.0f / 1024.0f), c.radius});
        }
        return m_foes;
    }

    Target ground(int slot) override {
        const std::uint32_t at = m_session.world.address(slot);
        if (at == 0 || m_session.world.is_enemy(at)) return {};
        return {slot, m_session.world.identity(at)};
    }
    bool follow(Target ground, Vec& at) override {
        const std::uint32_t moby = m_session.world.address(ground.slot);
        if (moby == 0 || m_session.world.identity(moby) != ground.identity || m_session.mod.memory().read<std::uint8_t>(moby + 0x20) >= 0x80) return false;
        at = m_session.world.vec(moby + 0x10);
        return true;
    }

    void hurt(int slot, std::uint32_t mask, float damage, Vec from, Vec way) override {
        // One that a weapon has taken out of the game cannot be hurt any more.
        const std::uint32_t at = m_session.world.address(slot);
        if (at != 0 && !m_session.world.still(at)) m_session.post(m_weapon, from, {slot, mask, damage, way});
    }
    void hurt_around(Vec centre, float reach, float damage, Vec way) override {
        for (const Body& b : m_session.world.bodies()) {
            if (length(b.centre - centre) <= reach + b.radius) hurt(b.slot, kSplashHit, damage, centre, way);
        }
    }
    bool heal() override { return m_session.hero.heal(m_stats); }
    void noise(Noise noise, Vec at) override { play(noise == Noise::Hit ? Clip::Hit : Clip::Unfold, at); }

    // ---- for the mod ----

    void leave_level() override {
        m_shields.clear();
        m_barrier.forget();
        m_thrower.put_away();
        m_looks.clear();
        m_blasts.clear();
        m_foes.clear();
        m_marked = m_looked = m_glows = false;
        m_bodies->forget();
        hush();
    }
    void enter_level() override {
        m_bodies->restart(m_session.mod);
        m_quads.restart();
        m_bolt_art.look();
    }

    void idle() override { hush(); }

    void tick() override {
        orw_weapon_info info{};
        info.size = sizeof info;
        const bool known = m_session.framework->info(m_weapon, &info) == ORW_OK, held = known && info.in_hand != 0;
        const std::size_t level = std::clamp<std::size_t>(known ? info.level : 1, 1, kLevels) - 1;
        if (!held) m_thrower.put_away(), m_marked = m_glows = false;

        m_looked = false;
        for (const std::uint32_t id : m_barrier.take_hits()) m_shields.strike(id);
        m_shields.step(level, *m_balance, master(), *this, [this](const Glint& g) { m_session.particles.add(g); });
        m_barrier.stand(m_shields.all());
        show();

        const View& view = m_session.view;
        // Without a camera nothing can face it.
        if (m_quads.ready() && length(view.up) > 0.5f) make_looks(level);
        m_blasts.tick(view.eye);
        m_quads.seen(m_looks.quads());
        m_bolt_art.tick(!m_shields.bolts().empty());
        // Marked anew each tick the glove is in hand.
        m_marked = m_glows = false;
    }

    bool drawing() const override { return !m_looks.quads().empty() || !m_shields.bolts().empty(); }
    void draw() override {
        m_quads.draw(m_looks.quads());
        m_bolt_art.draw(m_shields.bolts());
    }

private:
    using StopPose = void (*)();
    // The glove class's two points, in its own axes: where a shield leaves it, and where it glows.
    static constexpr Vec kPalm = {0.1052f, -0.3299f, 0.0423f}, kGlows = {0.1052f, -0.389f, 0.0168f};

    static bool stands_on(Vec normal) { return normal.z > 0.9f; }

    void play(Clip clip, Vec at) { m_sounds.play(m_session.mod, static_cast<std::size_t>(clip), at, m_session.view.eye); }

    Master master() const {
        const Hero& hero = m_session.hero;
        return {hero.position(), hero.forward(), hero.side(), hero.up(), hero.health(), hero.most_health(m_stats)};
    }

    // Their bodies, and the sound of the nearest.
    void show() {
        const Vec ear = m_session.view.eye;
        const Shield* near = nullptr;
        m_bodies->begin();
        for (const Shield& s : m_shields.all()) {
            m_bodies->show(m_session.mod, s.id, s.at, s.x * m_scale, s.y * (s.width * m_scale), s.z * (s.height * m_scale), Looks::body(s), Looks::body_colour(s));
            if (s.whole() && (near == nullptr || length(s.at - ear) < length(near->at - ear))) near = &s;
        }
        m_bodies->end(m_session.mod);
        if (near != nullptr) {
            m_sounds.hold(m_session.mod, static_cast<std::size_t>(Clip::Hum), near->at, ear, m_hum);
        } else {
            hush();
        }
    }
    void hush() { Sounds::stop(m_session.mod, m_hum); }

    void make_looks(std::size_t level) {
        const View& view = m_session.view;
        m_looks.start({view.eye, view.forward, view.up});
        m_looks.shields(m_shields, level, m_session.hero.position() + Vec{0.0f, 0.0f, 0.8f}, m_blasts);
        Vec glow, along;
        if (m_glows && !m_session.hero.in_first_person() && m_session.hero.muzzle(kGlows, glow, along)) m_looks.glove(glow);
        if (m_marked) m_looks.landing(m_mark, m_mark_normal, stands_on(m_mark_normal));
        m_looks.finish();
    }

    Session& m_session;
    std::uint32_t m_weapon = 0;  // the framework's handle
    const Balance* m_balance = nullptr;
    Pace m_pace;
    Thrower m_thrower;
    Shields m_shields;
    Barrier m_barrier;
    Looks m_looks;
    Blasts m_blasts;
    GameQuads m_quads;
    LightningArt m_bolt_art;
    Sounds m_sounds;
    std::uint32_t m_stats;  // the address of what the player has
    StopPose m_stop_pose = nullptr;
    std::unique_ptr<Shapes> m_bodies;
    float m_scale = 1.0f;
    std::vector<Foe> m_foes;
    bool m_looked = false, m_marked = false, m_glows = false, m_told = false;
    Vec m_mark, m_mark_normal;
    std::uint32_t m_hum = 0;  // the voice
};

}  // namespace rac3::holo_shield
