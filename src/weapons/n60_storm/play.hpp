// SPDX-License-Identifier: GPL-3.0-or-later
// The N60 Storm in the running game: what its bullets meet and hurt there, the gun in hand, and how all of it looks
// and sounds.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "shared/blast.hpp"
#include "shared/game_quads.hpp"
#include "shared/held_prop.hpp"
#include "shared/markers.hpp"
#include "shared/session.hpp"
#include "shared/shapes.hpp"
#include "shared/sounds.hpp"
#include "shared/targeting.hpp"
#include "shared/weapon.hpp"
#include "weapons/n60_storm/assets.hpp"
#include "weapons/n60_storm/gun.hpp"
#include "weapons/n60_storm/looks.hpp"
#include "weapons/n60_storm/n60_storm.hpp"
#include "weapons/n60_storm/storm.hpp"

namespace rac3::n60_storm {

class Play final : public Game, public Field, public Weapon {
public:
    explicit Play(Session& session)
        : m_session(session), m_storm(session.pal()), m_looks(session.pal()), m_blasts(session.particles), m_quads(session.mod),
          m_glow(session.pal()) {}

    // Registers it with the framework, drawn and heard with `assets`. Returns ORW_OK or ORW_E_*.
    std::int32_t add(BalanceMode mode, const Assets& assets) {
        m_guns = assets.guns;
        m_bullet = assets.bullet;
        m_bullets = std::make_unique<Shapes>(m_bullet.mesh);
        for (const Clip& c : assets.noises) m_sounds.add(m_session.mod, {c.file}, c.range);
        if (!m_quads.use(assets.pictures)) {
            m_session.mod.info("N60 Storm effects: RAC3's pictures are too large, so this mod's own are used");
            m_quads.use(own_pictures());
        }
        return register_weapon(*m_session.framework, mode, assets, *this, m_storm, m_weapon);
    }

    // ---- for the trigger ----

    bool playing() override { return m_session.playing(); }
    void hide_stock_targeting() override { m_session.hero.hold_lancer_targeting(); }
    bool may_fire() override { return m_session.hero.may_fire(); }
    bool aiming() override { return m_session.hero.in_first_person(); }

    bool stance(std::size_t level, Stance& out) override {
        Vec along, x, y, z;
        const Hero& hero = m_session.hero;
        if (!hero.muzzle({}, out.gun, x)) return false;
        hero.muzzle({1.0f, 0.0f, 0.0f}, x, along), hero.muzzle({0.0f, 1.0f, 0.0f}, y, along), hero.muzzle({0.0f, 0.0f, 1.0f}, z, along);
        out.x = unit(x - out.gun), out.y = unit(y - out.gun), out.z = unit(z - out.gun);
        const auto& muzzles = muzzles_of(level);
        for (std::size_t i = 0; i < muzzles.size(); ++i) {
            if (!m_session.muzzle(muzzles[i], out.muzzles[i], along)) return false;
        }
        const bool eye = hero.in_first_person();
        // Along the barrel in the states that turn the gun, and the way his body faces otherwise.
        out.aim = eye || hero.gun_turns() ? unit(along, hero.forward()) : hero.forward();
        out.free_aim = eye || hero.gun_turns();
        View now;
        if (eye && m_session.camera.view(now)) {
            // Both would leave from one place there.
            for (std::size_t i = 0; i < muzzles.size(); ++i) out.muzzles[i] = out.muzzles[i] + now.up * muzzles[i].x + now.left * muzzles[i].z;
        }
        return true;
    }

    bool target(Vec from, const Cone& cone, Candidate& found) override {
        const std::vector<Candidate> all = pick_targets(from, m_session.hero.forward(), cone, enemies(), 1,
                                                        [&](const Candidate& c) { return m_session.world.sees(from, c); });
        if (all.empty()) return false;
        found = all.front();
        return true;
    }

    void mark(const Candidate& found) override { m_marked = {found}; }
    Field& field() override { return *this; }

    void fired() override {
        m_session.start_firing_pose();
        if (m_storm.last()) m_motion.fired();
        m_session.rumble.start_small(rumble(m_session.pal()));
    }
    void hold_firing_pose() override { m_session.hero.hold_firing_pose(); }

    // ---- for the storm ----

    bool shot(Vec from, Vec to, Contact& contact) override { return m_session.world.shot(from, to, contact); }
    std::vector<Body> bodies() override { return m_session.world.bodies(); }
    std::uint32_t identity(int slot) override {
        const std::uint32_t at = m_session.world.address(slot);
        return at != 0 ? m_session.world.identity(at) : 0;
    }
    std::vector<Candidate> enemies() override {
        std::vector<Candidate> all = m_session.world.candidates();
        all.erase(std::remove_if(all.begin(), all.end(),
                                 [&](const Candidate& c) { return c.breakable || m_session.world.still(m_session.world.address(c.target.slot)); }),
                  all.end());
        return all;
    }
    bool aim(Target target, Vec& at) override { return m_session.world.aim(target, at); }
    bool follow(Target target, Vec& aim) override {
        const std::uint32_t at = m_session.world.address(target.slot);
        if (at == 0 || !m_session.world.is_enemy(at) || m_session.world.still(at)) return false;
        const std::uint32_t record = m_session.world.target_record(at);
        return record != 0 && m_session.mod.memory().read<float>(record) > 0.0f && m_session.world.aim(target, aim);
    }

    void hurt(const Body& victim, float damage, Vec from, Vec push) override {
        // One that another weapon has taken out of the game cannot be hurt any more.
        if (m_session.world.still(m_session.world.address(victim.slot))) return;
        m_session.post(m_weapon, from, {victim.slot, kBulletHit, damage, push});
    }

    bool spend() override { return m_session.framework->shoot(m_weapon) == ORW_OK; }

    void noise(Noise noise) override {
        m_sounds.play(m_session.mod, clip_of(noise, m_storm.last()), m_storm.stance().gun, m_session.view.eye);
    }

    // ---- for the mod ----

    void leave_level() override {
        m_storm.clear();
        m_looks.clear();
        m_blasts.clear();
        m_marked.clear();
        m_bullets->forget();
        m_motion.put_away();
        m_glow_prop.restart();
    }
    void enter_level() override {
        m_bullets->restart(m_session.mod);
        m_markers.restart(m_session.mod);
        m_quads.restart();
    }

    void idle() override {
        float frame[16];
        if (m_session.framework->model_frame(m_weapon, frame) != ORW_OK) m_glow_prop.hide(m_session.mod);
    }

    void tick() override {
        orw_weapon_info info{};
        info.size = sizeof info;
        const bool known = m_session.framework->info(m_weapon, &info) == ORW_OK, held = known && info.in_hand != 0;
        const std::size_t level = std::clamp<std::size_t>(known ? info.level : 1, 1, kLevels) - 1;
        const bool last = level + 1 == kLevels;
        // The N90 is held in both hands, the N60 in one.
        if (held && last) m_session.hero.hold_in_both_hands();
        if (!held) m_storm.put_away();
        // Marked anew each tick the gun is in hand.
        m_markers.draw(m_session.mod, m_session.camera, m_marked, m_session.seconds);
        m_marked.clear();
        m_storm.step(*this);

        const std::uint32_t lamp = tick_gun(held, level);
        const View& view = m_session.view;
        // Without a camera nothing can face it.
        if (m_quads.ready() && length(view.up) > 0.5f) {
            // The first tick in hand may come before the trigger's, without a place for the gun.
            const bool ready = held && length(m_storm.stance().aim) > 0.5f;
            m_looks.tick(m_storm, ready ? lamp : 0, {view.eye, view.forward, view.up}, m_session.particles, m_blasts);
        }
        m_blasts.tick(view.eye);
        m_quads.seen(m_looks.quads());
        show_bullets();
        m_storm.done();
    }

    bool drawing() const override { return !m_looks.quads().empty(); }
    void draw() override { m_quads.draw(m_looks.quads()); }

private:
    // The kind of hit RAC3's and RAC2's guns post for a bullet.
    static constexpr std::uint32_t kBulletHit = 0x10000;

    // V5's, until they hit something.
    void show_bullets() {
        const openrac::Mod& mod = m_session.mod;
        m_bullets->begin();
        for (const Bullet& b : m_storm.bullets()) {
            if (!b.last() || b.over) continue;
            Vec x = {1.0f, 0.0f, 0.0f}, y = {0.0f, 1.0f, 0.0f};  // RAC3 does not turn its own
            if (m_bullet.turns) x = unit(b.velocity), y = unit(cross({0.0f, 0.0f, 1.0f}, x), y);
            m_bullets->show(mod, b.id, b.at, x * m_bullet.scale, y * m_bullet.scale, cross(x, y) * m_bullet.scale);
        }
        m_bullets->end(mod);
    }

    // The gun's movements and its glow, whose colour it returns as 0xBBGGRR. 0 without a gun of RAC3's.
    std::uint32_t tick_gun(bool held, std::size_t level) {
        if (!held || level >= m_guns.size() || m_guns[level].model.empty()) {
            m_motion.put_away();
            m_glow_prop.hide(m_session.mod);
            return 0;
        }
        const Gun& gun = m_guns[level];
        const std::int32_t drawn = m_session.hero.drawn();
        const auto pose = m_motion.tick(gun, m_session.seconds, static_cast<float>(drawn) * m_session.seconds);
        const GunGlow::Colour glow = m_glow.tick(drawn, level + 1 == kLevels);
        if (m_session.framework->model_animate(m_weapon, pose.clip, pose.seconds, 0) == ORW_OK && !gun.glow.empty()) {
            // Its model is as bright as OpenRAC goes, 255.
            m_glow_prop.show(m_session.mod, gun.glow, gun.scale, {glow[0] / 255.0f, glow[1] / 255.0f, glow[2] / 255.0f}, pose.clip, pose.seconds);
        } else {
            m_glow_prop.hide(m_session.mod);
        }
        const auto part = [&](std::size_t i) { return static_cast<std::uint32_t>(glow[i]); };
        return part(2) << 16 | part(1) << 8 | part(0);
    }

    Session& m_session;
    std::uint32_t m_weapon = 0;  // the framework's handle
    Storm m_storm;
    Looks m_looks;
    Blasts m_blasts;
    GameQuads m_quads;
    Sounds m_sounds;
    Shape m_bullet;
    std::unique_ptr<Shapes> m_bullets;
    std::vector<Candidate> m_marked;
    Markers m_markers{"assets/marker.glb"};
    std::vector<Gun> m_guns;
    GunMotion m_motion;
    GunGlow m_glow;
    HeldProp m_glow_prop;
};

}  // namespace rac3::n60_storm
