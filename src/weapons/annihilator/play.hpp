// SPDX-License-Identifier: GPL-3.0-or-later
// The Annihilator in the running game: what its shots meet and hurt there, the gun in hand, and how all of it
// looks and sounds.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "shared/game_bounce.hpp"
#include "shared/game_light.hpp"
#include "shared/game_quads.hpp"
#include "shared/glow_quads.hpp"
#include "shared/held_prop.hpp"
#include "shared/markers.hpp"
#include "shared/session.hpp"
#include "shared/sounds.hpp"
#include "shared/targeting.hpp"
#include "shared/weapon.hpp"
#include "weapons/annihilator/annihilator.hpp"
#include "weapons/annihilator/assets.hpp"
#include "weapons/annihilator/effects.hpp"
#include "weapons/annihilator/gun.hpp"
#include "weapons/annihilator/pictures.hpp"
#include "weapons/annihilator/shapes.hpp"
#include "weapons/annihilator/shots.hpp"

namespace rac3::annihilator {

class Play final : public Game, public Field, public Weapon {
public:
    explicit Play(Session& session)
        : m_session(session), m_shots(session.seconds * 60.0f), m_effects(session.particles), m_bounce(session.mod, session.hero),
          m_quads(session.mod), m_light(session.mod), m_motion(session.pal()), m_glow(session.pal()) {}

    // Registers it with the framework, drawn and heard with `assets`. Returns ORW_OK or ORW_E_*.
    std::int32_t add(BalanceMode mode, const Assets& assets) {
        m_guns = assets.guns;
        m_rocket = assets.rocket, m_last_rocket = assets.last_rocket;
        m_mine = assets.mine, m_heavy_mine = assets.heavy_mine, m_seeker = assets.seeker;
        m_rockets = std::make_unique<Shapes>(m_rocket.mesh);
        m_mines = std::make_unique<Shapes>(m_mine.mesh);
        m_seekers = std::make_unique<Shapes>(m_seeker.mesh);
        for (const Clip& c : assets.noises) m_sounds.add(m_session.mod, {c.file}, c.range);
        if (!m_quads.use(assets.pictures)) {
            m_session.mod.info("Annihilator glows: RAC3's pictures are too large, so this mod's own are used");
            m_quads.use(own_pictures());
        }
        return register_weapon(*m_session.framework, mode, assets, *this, m_shots, m_weapon);
    }

    // ---- for the trigger ----

    bool playing() override { return m_session.playing(); }
    void hide_stock_targeting() override { m_session.hero.hold_lancer_targeting(); }
    bool may_fire() override { return m_session.hero.may_fire() && m_session.hero.drawn() >= (m_session.pal() ? 23 : 28); }
    bool aiming() override { return m_session.hero.in_first_person(); }
    bool gun_turns() override { return m_session.hero.gun_turns(); }
    bool recoiling() override { return m_motion.recoiling(); }

    bool target(const Cone& cone, Candidate& found) override {
        Vec gun, along;
        if (!m_session.hero.muzzle({}, gun, along)) return false;
        const Vec from = m_session.hero.position() + m_session.hero.up() * 0.75f;
        const std::vector<Candidate> all = pick_targets(from, along, cone, m_session.world.candidates(), 1,
                                                        [&](const Candidate& c) { return m_session.world.sees(from, c); });
        if (all.empty()) return false;
        found = all.front();
        return true;
    }

    bool holds(Target target, Vec& aim) override {
        const std::uint32_t at = m_session.world.address(target.slot);
        Vec place;
        return at != 0 && m_session.world.is_enemy(at) && m_session.world.find(target, place, aim);
    }

    void mark(const Candidate& found) override { m_marked = {found}; }

    // As both games look for one: within 1 of a point 1 ahead of the gun and 0.275 to its side.
    bool breakable_at_muzzle(Candidate& found) override {
        Vec from, along;
        if (!m_session.hero.muzzle({0.275f, -1.0f, 0.0f}, from, along)) return false;
        for (const Candidate& c : m_session.world.candidates()) {
            if (!c.breakable || length(c.aim - from) > 1.0f + c.radius) continue;
            found = c;
            return true;
        }
        return false;
    }

    bool muzzle(Vec offset, Vec& from, Vec& direction) override { return m_session.muzzle(offset, from, direction); }
    Vec forward() override { return m_session.hero.forward(); }

    void fired(std::size_t level) override {
        Vec from, along;
        if (!m_session.hero.muzzle(kMuzzle, from, along)) return;
        m_motion.fired();
        m_effects.muzzle(from, m_session.hero.aim(), m_session.hero.moves() * (1.0f / m_session.seconds));
        play(level + 1 == kLevels ? Noise::LastShot : Noise::Shot, from);
        m_session.rumble.start(kRumble, rumble_ticks(m_session.pal()));
    }

    void click(bool last) override {
        Vec gun, along;
        if (m_session.hero.muzzle({}, gun, along)) play(last ? Noise::LastEmpty : Noise::Empty, gun);
    }

    void start_firing_pose() override { m_session.start_firing_pose(); }
    void hold_firing_pose() override { m_session.hero.hold_firing_pose(); }

    // ---- for the shots ----

    bool shot(Vec from, Vec to, Contact& contact) override { return m_session.world.shot(from, to, contact); }
    bool ground(Vec from, Vec to, Vec& point) override { return m_session.world.ground(from, to, point); }
    bool find(Target target, Vec& place, Vec& aim) override { return m_session.world.find(target, place, aim); }

    std::vector<Near> near(Vec centre, float reach) override {
        struct Found {
            Near near;
            float away;
        };
        std::vector<Found> found;
        for (const Body& b : m_session.world.bodies()) {
            const float away = length(b.centre - centre);
            if ((!b.enemy && !b.breakable) || away > reach + b.radius) continue;
            const std::uint32_t at = m_session.world.address(b.slot);
            Near n;
            n.target = {b.slot, m_session.world.identity(at)};
            // One that another weapon has taken out of the game cannot be hurt any more, nor one that is dead.
            if (at == 0 || m_session.world.still(at) || !m_session.world.aim(n.target, n.aim)) continue;
            n.enemy = b.enemy && !b.breakable;
            if (n.enemy && !(m_session.mod.memory().read<float>(m_session.world.target_record(at)) > 0.0f)) continue;
            n.place = m_session.world.pose(at).place;
            Vec place, aim;
            n.drawn = m_session.world.find(n.target, place, aim);
            found.push_back({n, away - b.radius});
        }
        std::stable_sort(found.begin(), found.end(), [](const Found& a, const Found& b) { return a.away < b.away; });
        std::vector<Near> all;
        for (const Found& f : found) all.push_back(f.near);
        return all;
    }

    bool follow(Target target, Vec& aim) override {
        const std::uint32_t at = m_session.world.address(target.slot);
        if (at == 0 || !m_session.world.is_enemy(at) || m_session.world.still(at)) return false;
        const std::uint32_t record = m_session.world.target_record(at);
        return record != 0 && m_session.mod.memory().read<float>(record) > 0.0f && m_session.world.aim(target, aim);
    }

    Swept sweep(const Sweep& sweep) override { return m_bounce.sweep(sweep); }

    void hit(int slot, std::uint32_t mask, float damage, Vec from, Vec push) override {
        m_session.post(m_weapon, from, {slot, mask, damage, unit(push, {0.0f, 0.0f, 1.0f})});
    }

    void flew(const Rocket& rocket) override { m_effects.flew(rocket); }
    void burst(const Rocket& rocket, const Contact& contact) override {
        play(rocket.level + 1 == kLevels ? Noise::LastBlast : Noise::Blast, rocket.at);
        m_effects.burst(rocket, contact, m_session.view.eye);
    }
    void bounced(const Mine& mine) override { play(Noise::MineBounce, mine.at); }
    void burst(const Mine& mine) override {
        play(Noise::MineBurst, mine.at);
        m_effects.burst(mine, m_session.view.eye);
    }
    void flew(const Seeker& seeker, float travelled) override {
        m_effects.flew(seeker, travelled, length(seeker.at - m_session.hero.position()) < 30.0f);
    }
    void burst(const Seeker& seeker) override {
        play(Noise::SeekerBurst, seeker.at);
        m_effects.burst(seeker, m_session.view.eye);
    }

    // ---- for the mod ----

    void leave_level() override {
        m_shots.clear();
        m_effects.clear();
        m_glows.clear();
        m_marked.clear();
        m_rockets->forget(), m_mines->forget(), m_seekers->forget();
        m_motion.put_away();
        m_light.forget();
        m_glow_prop.restart();
    }
    void enter_level() override {
        m_rockets->restart(m_session.mod), m_mines->restart(m_session.mod), m_seekers->restart(m_session.mod);
        m_markers.restart(m_session.mod);
        m_quads.restart();
    }

    void idle() override {
        float frame[16];
        if (m_session.framework->model_frame(m_weapon, frame) != ORW_OK) m_glow_prop.hide(m_session.mod);
    }

    void tick() override {
        // Marked anew each tick the gun is in hand.
        m_markers.draw(m_session.mod, m_session.camera, m_marked, m_session.seconds);
        m_marked.clear();
        tick_gun();
        m_shots.tick(m_session.hero.position(), m_session.view.eye, *this);
        m_effects.tick(m_session.view.eye);
        show_shots();
        make_glows();
    }

    bool drawing() const override { return !m_glows.empty(); }
    void draw() override { m_quads.draw(m_glows); }

    // Over the level, each frame.
    void draw_over(const openrac_overlay& overlay) const override {
        const float flash = m_effects.flash();
        if (flash <= 0.0f || !openrac::overlay_set_blend(&overlay, OPENRAC_OVERLAY_BLEND_ADD)) return;
        overlay.rect(overlay.context, 0.0f, 0.0f, 512.0f, 448.0f,
                     0xFFFFFF00u | static_cast<std::uint32_t>(std::lround(std::min(flash, 1.0f) * 255.0f)));
    }

private:
    void play(Noise noise, Vec from) { m_sounds.play(m_session.mod, static_cast<std::size_t>(noise), from, m_session.view.eye); }

    void show_shots() {
        const openrac::Mod& mod = m_session.mod;
        m_rockets->begin(), m_mines->begin(), m_seekers->begin();
        for (const Rocket& r : m_shots.rockets()) {
            const float size = (r.level + 1 == kLevels ? m_last_rocket : m_rocket).scale;
            const Vec side = unit(cross({0.0f, 0.0f, 1.0f}, r.way), {0.0f, 1.0f, 0.0f});
            m_rockets->show(mod, r.id, r.at, r.way * size, side * size, cross(r.way, side) * size);
        }
        for (const Mine& m : m_shots.mines()) {
            const float size = (m.heavy ? m_heavy_mine : m_mine).scale;
            m_mines->show(mod, m.id, m.at, m.axes[0] * size, m.axes[1] * size, m.axes[2] * size);
        }
        for (const Seeker& s : m_shots.seekers()) {
            const float size = m_seeker.scale;
            m_seekers->show(mod, s.id, s.at, s.front * size, s.side * size, cross(s.front, s.side) * size);
        }
        m_rockets->end(mod), m_mines->end(mod), m_seekers->end(mod);
    }

    // annihilator_missile_draw_callback, which starts at a rocket's fourth tick. The small rockets have the same.
    void make_glows() {
        constexpr std::uint32_t kColour = 0x103080;
        m_glows.clear();
        if (!m_quads.ready()) return;
        const Vec eye = m_session.view.eye;
        const auto glow = [&](Vec tail, const std::array<Vec, 4>& trail) {
            random_roll_glow(m_glows, kGlow, tail, kColour, eye, m_random);
            arc_glow(m_glows, kArc, tail, trail, kColour, eye, m_random);
        };
        for (const Rocket& r : m_shots.rockets()) {
            if (r.ticks > 3) glow(r.tail(), r.trail);
        }
        for (const Seeker& s : m_shots.seekers()) glow(s.tail(), s.trail);
    }

    // The gun's movements, its glow, its smoke and the light at its muzzle.
    void tick_gun() {
        orw_weapon_info info{};
        info.size = sizeof info;
        Vec from, along, gun_at, side, back;
        if (m_session.framework->info(m_weapon, &info) != ORW_OK || !info.in_hand || info.level < 1 || info.level > m_guns.size() ||
            !m_session.hero.muzzle(kMuzzle, from, along) || !m_session.hero.muzzle({}, gun_at, along)) {
            m_motion.put_away();
            m_light.out();
            m_glow_prop.hide(m_session.mod);
            return;
        }
        m_session.hero.muzzle({1.0f, 0.0f, 0.0f}, side, along), m_session.hero.muzzle({0.0f, 1.0f, 0.0f}, back, along);
        m_effects.muzzle_smoke(gun_at, side - gun_at, back - gun_at);
        const Gun& gun = m_guns[info.level - 1];
        const std::int32_t drawn = m_session.hero.drawn();
        const auto pose = m_motion.tick(gun, m_session.seconds, static_cast<float>(drawn) * m_session.seconds);
        const float glow = m_glow.tick(drawn);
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

    Session& m_session;
    std::uint32_t m_weapon = 0;  // the framework's handle
    Shots m_shots;
    Effects m_effects;
    GameBounce m_bounce;
    GameQuads m_quads;
    Quads m_glows;
    Random m_random{29};
    Sounds m_sounds;
    Shape m_rocket, m_last_rocket, m_mine, m_heavy_mine, m_seeker;
    std::unique_ptr<Shapes> m_rockets, m_mines, m_seekers;
    std::vector<Candidate> m_marked;
    Markers m_markers{"assets/marker.glb"};
    std::vector<Gun> m_guns;
    GameLight m_light;
    GunMotion m_motion;
    GunGlow m_glow;
    HeldProp m_glow_prop;
};

}  // namespace rac3::annihilator
