// SPDX-License-Identifier: GPL-3.0-or-later
// The Flux Rifle in the running game: what its shots meet and hurt there, the gun in hand and its scope, and how all of
// it looks and sounds.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/blast.hpp"
#include "shared/game_light.hpp"
#include "shared/game_quads.hpp"
#include "shared/session.hpp"
#include "shared/sounds.hpp"
#include "shared/weapon.hpp"
#include "weapons/flux_rifle/assets.hpp"
#include "weapons/flux_rifle/flux_rifle.hpp"
#include "weapons/flux_rifle/game_scope.hpp"
#include "weapons/flux_rifle/gun.hpp"
#include "weapons/flux_rifle/looks.hpp"
#include "weapons/flux_rifle/rifle.hpp"
#include "weapons/flux_rifle/scope.hpp"

namespace rac3::flux_rifle {

class Play final : public Game, public Field, public Weapon {
public:
    explicit Play(Session& session)
        : m_session(session), m_rifle(session.pal()), m_looks(m_rifle.pace()), m_blasts(session.particles), m_quads(session.mod),
          m_light(session.mod), m_game_scope(session.mod), m_mark(session.pal()) {}

    // Registers it with the framework, drawn and heard with `assets`. Returns ORW_OK or ORW_E_*.
    std::int32_t add(BalanceMode mode, const Assets& assets) {
        m_guns = assets.guns;
        for (const Clip& c : assets.noises) m_sounds.add(m_session.mod, c.files, c.range);
        if (!m_quads.use(assets.pictures)) {
            m_session.mod.info("Flux Rifle effects: RAC3's pictures are too large, so this mod's own are used");
            m_quads.use(own_pictures());
        }
        m_game_scope.use(assets.lenses);
        return register_weapon(*m_session.framework, mode, assets, *this, m_rifle, m_weapon);
    }

    // ---- for the trigger ----

    bool playing() override { return m_session.playing(); }
    void hide_stock_targeting() override { m_session.hero.hold_lancer_targeting(); }
    bool may_fire() override { return m_session.hero.may_fire(); }

    bool stance(Stance& out) override {
        const Hero& hero = m_session.hero;
        Vec along;
        if (!hero.muzzle({}, out.gun, along)) return false;
        View now;
        out.scoped = hero.through_scope() && m_session.camera.view(now);
        if (!out.scoped) {
            if (!m_session.muzzle(kMuzzle, out.muzzle, along)) return false;
            out.aim = unit(along, hero.forward());
            out.eye = out.muzzle, out.forward = out.aim;
            return true;
        }
        // flux_scope_beam_spawn's place for it, and aim_bend_to_point's way from there to what is in the middle of the
        // view.
        out.eye = now.eye, out.forward = now.forward;
        out.muzzle = now.eye + now.forward * 0.1f + now.up * -0.2f;
        Contact middle{now.eye + now.forward * kShotReach};
        m_session.world.shot(now.eye, middle.point, middle);
        out.aim = unit(middle.point - out.muzzle, now.forward);
        if (dot(out.aim, now.forward) < std::cos(20.0f * Scope::kDegree)) out.aim = now.forward;
        return true;
    }

    Field& field() override { return *this; }
    void start_firing_pose() override { m_session.start_firing_pose(); }
    void hold_firing_pose() override { m_session.hero.hold_firing_pose(); }
    void kick() override {
        m_motion.fired();
        m_session.rumble.start(kRumble, rumble_ticks(m_session.pal()));
    }

    // ---- for the rifle ----

    bool shot(Vec from, Vec to, Target ignored, Contact& contact) override { return m_session.world.shot_past(from, to, ignored, contact); }
    std::vector<Body> bodies() override { return m_session.world.bodies(); }
    std::uint32_t identity(int slot) override {
        const std::uint32_t at = m_session.world.address(slot);
        return at != 0 ? m_session.world.identity(at) : 0;
    }
    bool stops(int slot) override {
        const std::uint32_t at = m_session.world.address(slot);
        return at != 0 && (m_session.world.target_record(at) != 0 || m_session.world.is_breakable(at));
    }
    void hurt(const Body& victim, bool blast, float damage, Vec from, Vec push) override {
        // One that another weapon has taken out of the game cannot be hurt any more.
        if (m_session.world.still(m_session.world.address(victim.slot))) return;
        m_session.post(m_weapon, from, {victim.slot, blast ? kBlastHit : kShotHit, damage, push});
    }
    bool spend() override { return m_session.framework->shoot(m_weapon) == ORW_OK; }
    void noise(Noise noise) override {
        m_sounds.play(m_session.mod, static_cast<std::size_t>(noise), m_rifle.stance().gun, m_session.view.eye);
    }

    // ---- for the mod ----

    void leave_level() override {
        m_rifle.clear();
        m_looks.clear();
        m_blasts.clear();
        m_light.forget();
        m_lit = 0;
        m_game_scope.forget();
        m_scope = Scope();
        m_enemy = false;
        m_motion.put_away();
        hush();
        show_in_hand(true);
    }
    void enter_level() override { m_quads.restart(); }

    void idle() override {
        hush();
        // A scene has its own view of the level. A menu lies over this one.
        if (m_session.mod.play_status().phase == OPENRAC_PLAY_SCENE) m_game_scope.leave();
    }

    void tick() override {
        orw_weapon_info info{};
        info.size = sizeof info;
        const bool known = m_session.framework->info(m_weapon, &info) == ORW_OK, held = known && info.in_hand != 0;
        const std::size_t level = std::clamp<std::size_t>(known ? info.level : 1, 1, kLevels) - 1;
        if (held) {
            m_session.hero.hold_in_both_hands();
        } else {
            m_rifle.put_away();
        }
        m_rifle.step(*this);
        m_blasts.tick(m_session.view.eye);
        tick_scope(held, level, info.ammo);

        const View& view = m_session.view;
        // Without a camera nothing can face it.
        if (m_quads.ready() && length(view.up) > 0.5f) {
            m_looks.tick(m_rifle, m_session.hero.in_first_person(), {view.eye, view.forward, view.up}, m_session.particles, m_blasts);
        }
        m_quads.seen(m_looks.quads());
        shine(held);
        m_rifle.done();
        tick_gun(held, level);
    }

    bool drawing() const override { return !m_looks.quads().empty(); }
    void draw() override { m_quads.draw(m_looks.quads()); }

    void draw_under_hud(const openrac_overlay& overlay) const override { m_game_scope.draw(overlay, m_marked); }
    void draw_over(const openrac_overlay& overlay) const override {
        const float flash = m_blasts.flash();
        if (flash <= 0.0f || !openrac::overlay_set_blend(&overlay, OPENRAC_OVERLAY_BLEND_ADD)) return;
        overlay.rect(overlay.context, 0.0f, 0.0f, 512.0f, 448.0f,
                     0xFFFFFF00u | static_cast<std::uint32_t>(std::lround(std::min(flash, 1.0f) * 255.0f)));
    }

private:
    // The kinds of hit flux_shot_hit and flux_scope_beam_spawn post, the second from V4 on.
    static constexpr std::uint32_t kShotHit = 0x10000, kBlastHit = 0x110000;

    void tick_scope(bool held, std::size_t level, std::int32_t ammo) {
        const Stance& stance = m_rifle.stance();
        const bool on = held && m_session.hero.through_scope();
        m_scope.tick(on, m_rifle.ready(), (m_session.buttons & OPENRAC_PAD_R1) != 0, (m_session.buttons & OPENRAC_PAD_R2) != 0, level);
        if (on) {
            m_game_scope.look(m_scope);
        } else {
            m_game_scope.leave();
        }
        show_in_hand(!on);

        if (!on || m_scope.moves() != m_moves) hush();
        m_moves = m_scope.moves();
        if (m_moves != Scope::Moves::No) {
            const Noise noise = m_moves == Scope::Moves::In ? Noise::ZoomIn : Noise::ZoomOut;
            m_sounds.hold(m_session.mod, static_cast<std::size_t>(noise), stance.gun, m_session.view.eye, m_hum);
        }

        // Whether an enemy is in the middle of the view, every fourth tick.
        m_marked = false;
        if (!on) {
            m_enemy = false;
            m_wait = 0;
            return;
        }
        if (--m_wait < 0) {
            m_wait = 3;
            const View& view = m_session.view;
            Contact met;
            m_enemy = false;
            if (m_session.world.shot(view.eye, view.eye + view.forward * kShotReach, met) && met.moby >= 0) {
                for (const Body& b : m_session.world.bodies()) m_enemy = m_enemy || (b.slot == met.moby && (b.enemy || b.breakable));
            }
        }
        m_mark.tick(m_enemy);
        m_marked = m_mark.shown(m_enemy) && m_rifle.aimed() && ammo > 0;
    }

    void hush() { Sounds::stop(m_session.mod, m_hum); }

    // light_add at the muzzle, for half a second after a shot.
    void shine(bool held) {
        const int whole = m_rifle.pace().ticks(30);
        if (m_rifle.flash().any) m_lit = whole;
        if (!held || m_lit <= 0) {
            m_light.out();
            m_lit = 0;
            return;
        }
        const float part = static_cast<float>(m_lit--) / static_cast<float>(whole);
        m_light.shine(m_rifle.stance().muzzle + m_rifle.stance().aim * 1.5f, 10.0f, part, 0.7f * part, 0.0f);
    }

    // The framework's model of the gun would be in the way of the scope: a mod cannot hide it.
    void show_in_hand(bool shown) {
        if (shown == m_in_hand || m_guns.empty() || m_guns.front().model.empty()) return;
        constexpr float kNowhere[3] = {0.0f, 0.0f, 0.0f};
        if (m_session.framework->set_model_placement(m_weapon, shown ? 1.0f : 0.001f, kNowhere, kNowhere) == ORW_OK) m_in_hand = shown;
    }

    void tick_gun(bool held, std::size_t level) {
        if (!held || level >= m_guns.size() || m_guns[level].model.empty()) {
            m_motion.put_away();
            return;
        }
        const auto pose = m_motion.tick(m_guns[level], m_session.seconds, static_cast<float>(m_session.hero.drawn()) * m_session.seconds);
        m_session.framework->model_animate(m_weapon, pose.clip, pose.seconds, 0);
    }

    Session& m_session;
    std::uint32_t m_weapon = 0;  // the framework's handle
    Rifle m_rifle;
    Looks m_looks;
    Blasts m_blasts;
    GameQuads m_quads;
    GameLight m_light;
    int m_lit = 0;  // ticks left of it
    Sounds m_sounds;
    std::uint32_t m_hum = 0;  // the voice of the zoom, 0 for none
    Scope m_scope;
    Scope::Moves m_moves = Scope::Moves::No;
    GameScope m_game_scope;
    EnemyMark m_mark;
    bool m_enemy = false, m_marked = false;
    int m_wait = 0;
    bool m_in_hand = true;
    std::vector<Gun> m_guns;
    GunMotion m_motion;
};

}  // namespace rac3::flux_rifle
