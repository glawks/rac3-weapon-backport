// SPDX-License-Identifier: GPL-3.0-or-later
// The Spitting Hydra in the running game: what its arcs meet and hurt there, the gun in hand, and how all of it
// looks and sounds.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/damage.hpp"
#include "shared/game_light.hpp"
#include "shared/game_quads.hpp"
#include "shared/held_prop.hpp"
#include "shared/lightning_art.hpp"
#include "shared/session.hpp"
#include "shared/sounds.hpp"
#include "shared/targeting.hpp"
#include "shared/weapon.hpp"
#include "weapons/spitting_hydra/assets.hpp"
#include "weapons/spitting_hydra/gun.hpp"
#include "weapons/spitting_hydra/looks.hpp"
#include "weapons/spitting_hydra/spitting_hydra.hpp"
#include "weapons/spitting_hydra/storm.hpp"

namespace rac3::spitting_hydra {

class Play final : public Game, public Field, public Weapon {
public:
    explicit Play(Session& session)
        : m_session(session), m_storm(session.pal()), m_looks(session.pal()), m_quads(session.mod),
          m_bolt_art(session.mod, "the Spitting Hydra's bolts"), m_light(session.mod), m_glow(session.pal()) {}

    // Registers it with the framework, drawn and heard with `assets`. Returns ORW_OK or ORW_E_*.
    std::int32_t add(BalanceMode mode, const Assets& assets) {
        m_balance = &balance(mode);
        m_guns = assets.guns;
        for (const Clip& c : assets.noises) m_sounds.add(m_session.mod, {c.file}, c.range);
        if (!m_quads.use(assets.pictures)) {
            m_session.mod.info("Spitting Hydra effects: RAC3's pictures are too large, so this mod's own are used");
            m_quads.use(own_pictures());
        }
        return register_weapon(*m_session.framework, mode, assets, *this, m_storm, m_weapon);
    }

    // ---- for the trigger ----

    bool playing() override { return m_session.playing(); }
    void hide_stock_targeting() override { m_session.hero.hold_lancer_targeting(); }
    bool may_fire() override { return m_session.hero.may_fire(); }

    bool stance(std::size_t level, Stance& out) override {
        Vec along;
        const Hero& hero = m_session.hero;
        if (!m_session.muzzle(muzzle_of(level), out.muzzle, along) || !hero.muzzle({}, out.gun, along) ||
            !hero.muzzle(body_of(level), out.body, along)) {
            return false;
        }
        out.aim = hero.forward(), out.up = hero.up(), out.hero = hero.position();
        View now;
        const bool seen = m_session.camera.view(now);
        out.eye = seen ? now.eye : out.hero;
        out.first_person = hero.in_first_person();
        if (out.first_person && seen) {
            out.aim = now.forward;
            // Its place is the camera's then, so the charge's arcs end as far behind it.
            out.body = out.muzzle + now.up * -0.1f - now.forward * 0.6f;
        }
        m_last = level + 1 == kLevels;
        return true;
    }

    Field& field() override { return *this; }
    Particles& particles() override { return m_session.particles; }
    void start_firing_pose() override { m_session.start_firing_pose(); }
    void hold_firing_pose() override { m_session.hero.hold_firing_pose(); }
    void shake() override { m_session.rumble.start(kRumble, rumble_ticks(m_session.pal())); }

    // ---- for the storm ----

    // Never a crate: hydra_update calls gun_aim_target with a flag that leaves them out.
    std::vector<Candidate> ahead(Vec from, Vec aim) override { return pick(from, aim, kHoldCone, kMostSeen, false); }

    bool near(Vec from, Vec aim, Candidate& found) override {
        const std::vector<Candidate> all = pick(from, aim, kBoltCone, 1, true);
        if (all.empty()) return false;
        found = all.front();
        return true;
    }

    bool holds(Target target, Vec& aim) override {
        Vec place;
        const std::uint32_t at = m_session.world.address(target.slot);
        return at != 0 && !m_session.world.still(at) && m_session.world.find(target, place, aim);
    }
    bool aim(Target target, Vec& at) override { return m_session.world.aim(target, at); }

    bool shot(Vec from, Vec to, Contact& contact) override { return m_session.world.shot(from, to, contact); }
    bool wall(Vec from, Vec to, Vec& point) override {
        Contact contact;
        if (!m_session.world.wall(from, to, contact)) return false;
        point = contact.point;
        return true;
    }

    std::vector<Body> bodies() override { return m_session.world.bodies(); }
    std::uint32_t identity(int slot) override {
        const std::uint32_t at = m_session.world.address(slot);
        return at != 0 ? m_session.world.identity(at) : 0;
    }

    void hurt(const Body& victim, float damage, Vec from, Vec way) override {
        // One that another weapon has taken out of the game cannot be hurt any more.
        if (m_session.world.still(m_session.world.address(victim.slot))) return;
        m_session.post(m_weapon, from, {victim.slot, victim.breakable ? kCrateHit : kSplashHit, damage, way});
    }

    bool spend() override { return m_session.framework->shoot(m_weapon) == ORW_OK; }

    void noise(Noise noise) override {
        m_sounds.play(m_session.mod, clip_of(noise, m_last), m_storm.stance().gun, m_session.view.eye);
    }

    // ---- for the mod ----

    void leave_level() override {
        m_storm.clear();
        m_looks.clear();
        hush();
        m_light.forget();
        m_motion.put_away();
        m_glow_prop.restart();
    }
    void enter_level() override {
        m_quads.restart();
        m_bolt_art.look();
    }

    void idle() override {
        float frame[16];
        if (m_session.framework->model_frame(m_weapon, frame) != ORW_OK) m_glow_prop.hide(m_session.mod);
        hush();
    }

    void tick() override {
        orw_weapon_info info{};
        info.size = sizeof info;
        const bool known = m_session.framework->info(m_weapon, &info) == ORW_OK, held = known && info.in_hand != 0;
        const std::size_t level = std::clamp<std::size_t>(known ? info.level : 1, 1, kLevels) - 1;
        if (held) {
            m_session.hero.hold_in_both_hands();
        } else {
            m_storm.put_away();
        }
        m_storm.step(level, m_session.hero.position(), m_session.hero.up(), *m_balance, *this, m_session.particles);

        const View& view = m_session.view;
        // Without a camera nothing can face it.
        if (m_quads.ready() && length(view.up) > 0.5f) m_looks.tick(m_storm, held, {view.eye, view.forward, view.up});
        m_quads.seen(m_looks.quads());
        m_bolt_art.tick(!m_storm.bolts().empty());
        if (m_storm.glow() > 0.0f) {
            m_light.shine(m_storm.stance().muzzle, m_storm.glow() * 4.0f, m_random.between(0.1f, 0.35f), 0.35f, m_random.between(0.75f, 1.0f));
        } else {
            m_light.out();
        }
        if (m_storm.charging()) {
            m_sounds.hold(m_session.mod, clip_of(Noise::Charge, m_last), m_storm.stance().gun, view.eye, m_hum);
        } else {
            hush();
        }
        tick_gun(held, level);
    }

    bool drawing() const override { return !m_looks.quads().empty() || !m_storm.bolts().empty(); }
    void draw() override {
        m_quads.draw(m_looks.quads());
        m_bolt_art.draw(m_storm.bolts());
    }

private:
    static constexpr std::uint32_t kCrateHit = 0x10000;  // RAC3's

    std::vector<Candidate> pick(Vec from, Vec aim, const Cone& cone, std::size_t most, bool crates) const {
        std::vector<Candidate> near = m_session.world.candidates();
        if (!crates) near.erase(std::remove_if(near.begin(), near.end(), [](const Candidate& c) { return c.breakable; }), near.end());
        return pick_targets(from, aim, cone, near, most, [&](const Candidate& c) { return m_session.world.sees(from, c); });
    }

    void hush() { Sounds::stop(m_session.mod, m_hum); }

    // The gun's movements and its glow.
    void tick_gun(bool held, std::size_t level) {
        if (!held || level >= m_guns.size() || m_guns[level].model.empty()) {
            m_motion.put_away();
            m_glow_prop.hide(m_session.mod);
            return;
        }
        const Gun& gun = m_guns[level];
        const std::int32_t drawn = m_session.hero.drawn();
        const auto pose = m_motion.tick(gun, m_session.seconds, static_cast<float>(drawn) * m_session.seconds, m_storm.charging());
        const float glow = m_glow.tick(drawn);
        if (m_session.framework->model_animate(m_weapon, pose.clip, pose.seconds, 0) == ORW_OK) {
            // Its model is as bright as OpenRAC goes, 255.
            m_glow_prop.show(m_session.mod, gun.glow, gun.scale, glow / 255.0f, pose.clip, pose.seconds);
        } else {
            m_glow_prop.hide(m_session.mod);
        }
    }

    Session& m_session;
    std::uint32_t m_weapon = 0;  // the framework's handle
    const Balance* m_balance = nullptr;
    Storm m_storm;
    Looks m_looks;
    GameQuads m_quads;
    LightningArt m_bolt_art;
    GameLight m_light;
    Sounds m_sounds;
    std::uint32_t m_hum = 0;  // the voice of its charge, 0 for none
    bool m_last = false;      // V5's gun is in hand
    Random m_random{5};
    std::vector<Gun> m_guns;
    GunMotion m_motion;
    GunGlow m_glow;
    HeldProp m_glow_prop;
};

}  // namespace rac3::spitting_hydra
