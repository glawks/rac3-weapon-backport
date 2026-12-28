// SPDX-License-Identifier: GPL-3.0-or-later
// The RY3NO in the running game: its targets, its missiles and their hits, V5's strikes, the gun in
// hand, and how all of it looks and sounds.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "openrac/mod.hpp"

#include "shared/damage.hpp"
#include "shared/enemy_fades.hpp"
#include "shared/game_light.hpp"
#include "shared/held_prop.hpp"
#include "shared/markers.hpp"
#include "shared/missile_looks.hpp"
#include "shared/missiles.hpp"
#include "shared/ray_props.hpp"
#include "shared/session.hpp"
#include "shared/sounds.hpp"
#include "shared/targeting.hpp"
#include "shared/weapon.hpp"
#include "weapons/ry3no/assets.hpp"
#include "weapons/ry3no/deaths.hpp"
#include "weapons/ry3no/effects.hpp"
#include "weapons/ry3no/gun.hpp"
#include "weapons/ry3no/ry3no.hpp"

namespace rac3::ry3no {

class Play final : public Game, public Weapon {
public:
    explicit Play(Session& session)
        : m_session(session), m_effects(session.particles), m_deaths(session.particles), m_fades(session.enemies),
          m_light(session.mod), m_motion(session.pal()), m_glow(session.pal()) {}

    // Registers it with the framework, drawn and heard with `assets`. Returns ORW_OK or ORW_E_*.
    std::int32_t add(BalanceMode mode, const Assets& assets) {
        m_styles = assets.missiles;
        m_guns = assets.guns;
        m_rays.use(assets.ray);
        for (const Clip& c : assets.noises) m_sounds.add(m_session.mod, c.files, c.range);
        return register_weapon(*m_session.framework, mode, assets, *this, m_missiles, m_strikes, m_weapon);
    }

    bool playing() override { return m_session.playing(); }
    bool may_fire() override { return m_session.hero.may_fire(); }
    bool aiming() override { return m_session.hero.in_first_person(); }

    bool muzzle(Vec offset, Vec& from, Vec& direction) override { return m_session.muzzle(offset, from, direction); }
    bool gun_turns() override { return m_session.hero.gun_turns(); }

    std::vector<Candidate> targets(const Cone& cone, std::size_t most) override {
        // From the gun's own place, along his aim or its barrel.
        Vec gun, along;
        if (!m_session.hero.muzzle({}, gun, along)) return {};
        m_candidates = m_session.world.candidates();
        return pick_targets(gun, along, cone, m_candidates, most,
                            [&](const Candidate& c) { return m_session.world.sees(gun, c); });
    }

    // As both games look for one: within 1 of a point 1 ahead of the gun and 0.275 to its side.
    bool breakable_at_muzzle(Candidate& found) override {
        Vec from, along;
        if (!m_session.hero.muzzle({0.275f, -1.0f, 0.0f}, from, along)) return false;
        for (const Candidate& c : m_candidates) {
            if (!c.breakable || length(c.aim - from) > 1.0f + c.radius) continue;
            found = c;
            return true;
        }
        return false;
    }

    void mark(const std::vector<Candidate>& targets) override {
        m_marked = targets;
        m_session.hero.hold_lancer_targeting();  // it would add a mark of its own
    }

    void fired(std::size_t level, Vec muzzle) override {
        Vec from, along;
        if (!m_session.hero.muzzle(muzzle, from, along)) return;
        m_muzzle = muzzle;
        m_motion.fired();
        m_effects.muzzle(level, from, m_session.hero.aim(), m_session.hero.moves() * (1.0f / m_session.seconds));
        play(level == 0 ? Noise::FirstLaunch : Noise::LaterLaunch, from);
        if (level + 1 == kLevels) play(Noise::Charge, m_session.hero.position());
        m_session.rumble.start(kRumble, rumble_ticks(m_session.pal()));
    }

    bool recoiling() override { return m_motion.recoiling(); }

    void click() override {
        Vec gun, along;
        if (m_session.hero.muzzle({}, gun, along)) play(Noise::Empty, gun);
    }

    Vec rally(float ahead, float up) override { return m_session.hero.ahead(ahead, up); }

    void start_firing_pose() override { m_session.start_firing_pose(); }
    void hold_firing_pose() override { m_session.hero.hold_firing_pose(); }

    // Over the level, each frame.
    void draw_over(const openrac_overlay& overlay) const override {
        const float flash = m_strikes.flash();
        if (flash <= 0.0f || !openrac::overlay_set_blend(&overlay, OPENRAC_OVERLAY_BLEND_ADD)) return;
        overlay.rect(overlay.context, 0.0f, 0.0f, 512.0f, 448.0f,
                     0xFFFFFF00u | static_cast<std::uint32_t>(std::lround(flash * 255.0f)));
    }

    void leave_level() override {
        m_missiles.clear();
        m_strikes.clear();
        m_effects.clear();
        m_deaths.clear();
        m_fades.clear();
        m_motion.put_away();
        m_light.forget();
        m_glow_prop.restart();
    }

    void enter_level() override {
        m_looks.restart(m_session.mod, m_styles);
        m_markers.restart(m_session.mod);
        m_rays.restart(m_session.mod);
        log_ryno2();
    }

    void idle() override {
        if (!gun_shown()) m_glow_prop.hide(m_session.mod);
    }

    void tick() override {
        // Marked anew each tick the gun is in hand.
        m_markers.draw(m_session.mod, m_session.camera, m_marked, m_session.seconds);
        m_marked.clear();
        m_effects.tick(m_session.seconds);
        tick_gun();
        tick_strikes();
        tick_missiles();
        // After this tick's kills, so that theirs start at once.
        m_fades.tick(m_session.seconds);
        m_deaths.tick(m_session.seconds, m_fades.all(), m_session.view.eye, [this](Vec at) {
            Vec ground;
            const Vec up = {0.0f, 0.0f, 0.5f}, down = {0.0f, 0.0f, 30.0f};
            return m_session.world.ground(at + up, at - down, ground) ? ground.z : at.z - down.z;
        });
    }

private:
    struct End {
        Missile missile;
        Contact contact;
    };

    void tick_missiles() {
        if (m_missiles.all().empty()) return;
        // Where waiting missiles leave from: the last muzzle, once he has put the gun away. RAC3 has
        // them leave from the gun's own place, which is his hand; the owner wants the barrel.
        const auto waits = [](const Missile& m) { return m.waiting(); };
        Vec from, along;
        if (std::any_of(m_missiles.all().begin(), m_missiles.all().end(), waits) && muzzle(m_muzzle, from, along)) m_gun = from;
        m_ended.clear();
        m_missiles.tick(m_session.seconds, m_session.hero.position(), m_gun, m_session.world,
                        [this](const Missile& m, const Contact& c) { m_ended.push_back({m, c}); },
                        [this](const Missile& m) {
                            m_looks.release(m_session.mod, m);
                            // RAC3's V1 missiles also go off where the level's space ends.
                            if (m.outside && m.level == 0) m_effects.blast(m.level, m.position, m_session.view.eye);
                        });
        m_looks.draw(m_session.mod, m_missiles.all(), m_styles, m_session.view.eye, m_session.seconds);
        for (const Missile& m : m_missiles.all()) {
            if (!m.waiting()) m_effects.smoke(m.level, m.before, m.position, m.speed * m_session.seconds);
        }
        if (m_ended.empty()) return;
        const std::vector<Body> bodies = m_session.world.bodies();
        for (const End& end : m_ended) {
            show_end(end, bodies);
            for (const Hit& hit : hits_of(end.missile, end.contact, bodies)) {
                if (end.missile.level > 0 && kill(end.missile.warhead.weapon, end.contact.point, hit, kBurn)) continue;
                m_session.post(end.missile.warhead.weapon, end.contact.point, hit);
            }
        }
    }

    // Whether the framework has the gun's model in his hand.
    bool gun_shown() const {
        float frame[16];
        return m_session.framework->model_frame(m_weapon, frame) == ORW_OK;
    }

    // The gun's movements, its glow and the light at its muzzle.
    void tick_gun() {
        orw_weapon_info info{};
        info.size = sizeof info;
        Vec from, along;
        if (m_session.framework->info(m_weapon, &info) != ORW_OK || !info.in_hand || info.level < 1 ||
            info.level > m_guns.size() || !m_session.hero.muzzle(m_muzzle, from, along)) {
            m_motion.put_away();
            m_light.out();
            m_glow_prop.hide(m_session.mod);
            return;
        }
        const Gun& gun = m_guns[info.level - 1];
        const auto pose = m_motion.tick(gun, m_session.seconds, static_cast<float>(m_session.hero.drawn()) * m_session.seconds);
        const float glow = m_glow.tick(m_session.hero.drawn());
        if (!gun.model.empty() && m_session.framework->model_animate(m_weapon, pose.clip, pose.seconds, 0) == ORW_OK) {
            // Its model is as bright as OpenRAC goes, 255.
            m_glow_prop.show(m_session.mod, gun.glow, gun.scale, glow / 255.0f, pose.clip, pose.seconds);
        } else {
            m_glow_prop.hide(m_session.mod);
        }
        if (m_motion.lit()) {
            const float red = m_motion.brightness();
            m_light.shine(from + along + m_session.hero.up() * 0.3f, 8.0f, red, red * 0.8f, red * 0.5f);
        } else {
            m_light.out();
        }
    }

    void play(Noise noise, Vec from) { m_sounds.play(m_session.mod, static_cast<std::size_t>(noise), from, m_session.view.eye); }

    // V1's always goes off. From V2 on (func_L01_003DDDA8) only for what is no enemy within its
    // reach, or when there is nothing there: an enemy just takes the hit.
    void show_end(const End& end, const std::vector<Body>& bodies) {
        const Missile& m = end.missile;
        m_effects.smoke(m.level, m.before, end.contact.point, m.speed * m_session.seconds);
        if (m.level == 0) {
            play(Noise::FirstBlast, end.contact.point);
        } else {
            bool enemies = false, others = false;
            for (const Body& b : bodies) {
                if (length(b.centre - end.contact.point) > m.warhead.radius + b.radius) continue;
                (b.enemy ? enemies : others) = true;
            }
            if (enemies && !others) return;
        }
        m_effects.blast(m.level, end.contact.point, m_session.view.eye);
    }

    // The RYNOCIRATOR's strikes and their rays.
    void tick_strikes() {
        m_strikes.tick(m_session.seconds, m_session.view.eye, [&](const Strike& s) { strike(s, m_session.view); });
        std::vector<Vec> ways;
        for (const Ray& r : m_strikes.rays()) ways.push_back(r.along);
        // RAC3's 0x204080FF: orange, a quarter strong.
        const float colour[4] = {2.0f, 1.0f, 0.5f, 0.25f};
        m_rays.draw(m_session.mod, m_strikes.rays_from(), ways, m_strikes.ray_length(), m_session.view.eye, colour);
    }

    // On every enemy around it, if it sees the best of them. RAC3 takes only those in the picture
    // (gun_aim_target's s0): the owner wants those behind the camera too.
    void strike(const Strike& s, const View& view) {
        const Vec to_eye = unit(view.eye - s.place);
        const Vec shove = unit(cross({0.0f, 0.0f, 1.0f}, to_eye));
        for (const Candidate& c :
             pick_targets(s.place, view.forward, kStrikeCone, m_session.world.enemies(), kStrikeTargets,
                          [&](const Candidate& e) { return m_session.world.sees(s.place, e); })) {
            const Hit hit = {c.target.slot, kSplashHit, s.damage, shove};
            if (c.health <= s.damage) play(Noise::Strike, m_session.hero.position());
            if (!kill(s.weapon, c.aim, hit, kDust)) m_session.post(s.weapon, c.aim, hit);
        }
    }

    // What RAC2 mode's damage is measured against: 100 (balance_rac2.hpp).
    void log_ryno2() {
        const std::uint32_t record = m_session.mod.weapon_record(44);
        if (m_logged || record == 0) return;
        m_logged = true;
        const float damage = m_session.mod.memory().read<float>(record + 0x70);
        m_session.mod.info("for balance: RAC2's RYNO II does " + std::to_string(damage) + " damage a rocket");
    }

    // An enemy that `hit` kills burns away or turns to dust, as func_L01_003DDDA8 and func_L01_0040A8C0
    // have it. False when it takes the hit as any other.
    bool kill(std::uint32_t weapon, Vec p, Hit hit, Death death) {
        if (const Target whole = m_session.enemies.whole(hit.slot); whole && m_fades.has(whole)) return true;
        const Target enemy = m_session.enemies.doomed(hit.slot, hit.damage);
        if (!enemy || m_fades.full()) return false;
        Fading f;
        f.enemy = enemy;
        f.kind = death;
        f.tint = death == kDust ? kDustTint : kBurnTint;
        f.place = m_session.enemies.place(enemy);
        f.body = m_session.enemies.body(enemy);
        // The framework notes whose kill it will be from the hit. Held still, the enemy never reads it.
        hit.slot = enemy.slot;
        return m_session.post(weapon, p, hit) && m_fades.start(std::move(f));
    }

    Session& m_session;
    Effects m_effects;
    Deaths m_deaths;
    EnemyFades m_fades;
    Sounds m_sounds;
    std::vector<Gun> m_guns;
    GameLight m_light;
    GunMotion m_motion;
    GunGlow m_glow;
    HeldProp m_glow_prop;
    Vec m_muzzle;  // in the gun's own axes
    std::uint32_t m_weapon = 0;  // the framework's handle
    bool m_logged = false;
    Vec m_gun;  // its muzzle
    Missiles m_missiles;
    std::vector<End> m_ended;  // on something, this tick
    std::vector<MissileStyle> m_styles;
    MissileLooks m_looks;
    std::vector<Candidate> m_candidates, m_marked;
    Markers m_markers{"assets/marker.glb"};
    Strikes m_strikes;
    RayProps m_rays{"assets/ray.glb"};
};

}  // namespace rac3::ry3no
