// SPDX-License-Identifier: GPL-3.0-or-later
// The Rift Inducer in the running game: what its holes do there, the gun in hand, and how all of it looks
// and sounds.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <list>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "shared/damage.hpp"
#include "shared/game_light.hpp"
#include "shared/game_quads.hpp"
#include "shared/held_prop.hpp"
#include "shared/lightning_art.hpp"
#include "shared/session.hpp"
#include "shared/sounds.hpp"
#include "shared/weapon.hpp"
#include "weapons/rift_inducer/assets.hpp"
#include "weapons/rift_inducer/bolts.hpp"
#include "weapons/rift_inducer/crates.hpp"
#include "weapons/rift_inducer/gun.hpp"
#include "weapons/rift_inducer/looks.hpp"
#include "weapons/rift_inducer/rift_inducer.hpp"
#include "weapons/rift_inducer/rifts.hpp"

namespace rac3::rift_inducer {

class Play final : public Game, public Victims, public Struck, public Weapon {
public:
    explicit Play(Session& session)
        : m_session(session), m_rifts(session.pal() ? kPal : kNtsc), m_crates(session.mod, session.world),
          m_bolts(session.pal() ? kPal : kNtsc), m_bolt_art(session.mod, "the Rift Ripper's bolts"), m_quads(session.mod),
          m_looks(session.pal() ? kPal : kNtsc, session.particles), m_glow(session.pal()) {}

    // Registers it with the framework, drawn and heard with `assets`. Returns ORW_OK or ORW_E_*.
    std::int32_t add(BalanceMode mode, const Assets& assets) {
        m_balance = &balance(mode);
        m_guns = assets.guns;
        for (const Clip& c : assets.noises) m_sounds.add(m_session.mod, {c.file}, c.range);
        if (!m_quads.use(m_looks.use(assets.pictures))) {
            m_session.mod.info("Rift Inducer effects: RAC3's pictures are too large, so this mod's own are used");
            m_quads.use(m_looks.use(own_pictures()));
        }
        return register_weapon(*m_session.framework, mode, assets, *this, m_rifts, m_weapon);
    }

    bool playing() override { return m_session.playing(); }
    void hide_stock_targeting() override { m_session.hero.hold_lancer_targeting(); }
    bool may_fire() override { return m_session.hero.may_fire(); }

    bool aim(Vec muzzle, Vec& from, Vec& along, Vec& up, Vec& side) override {
        if (!m_session.muzzle(muzzle, from, along)) return false;
        // RAC3's goes where his body faces, or in first person where the camera looks.
        View now;
        if (!m_session.hero.in_first_person()) {
            along = m_session.hero.forward();
        } else if (m_session.camera.view(now)) {
            along = now.forward;
        }
        up = m_session.hero.up();
        side = m_session.hero.side();
        return true;
    }

    void fired(Vec muzzle, bool ripper) override {
        Vec from, along;
        if (!m_session.hero.muzzle(muzzle, from, along)) return;
        m_muzzle = muzzle;
        m_flash = true;
        m_motion.fired();
        play(ripper ? Noise::LastShot : Noise::Shot, from);
        m_session.rumble.start_small(rumble(m_session.pal()));
    }

    void click(bool ripper) override {
        Vec gun, along;
        if (m_session.hero.muzzle({}, gun, along)) play(ripper ? Noise::LastEmpty : Noise::Empty, gun);
    }

    void start_firing_pose() override { m_session.start_firing_pose(); }
    void hold_firing_pose() override { m_session.hero.hold_firing_pose(); }

    std::vector<Victim> near(Vec centre, float reach, float damage) override {
        std::vector<Victim> all;
        for (const Body& b : m_session.world.bodies()) {
            if (length(b.centre - centre) > reach + b.radius) continue;
            const std::uint32_t at = m_session.world.address(b.slot);
            if (m_session.world.still(at)) continue;
            if (b.breakable) {
                const Target crate = {b.slot, m_session.world.identity(at)};
                if (m_crates.may_take(crate)) all.push_back({crate, true});
            } else if (b.enemy) {
                note(at, damage);
                const Target enemy = m_session.enemies.doomed(b.slot, damage);
                if (enemy) all.push_back({enemy, false});
            }
        }
        return all;
    }

    bool take(const Victim& v, float damage, std::vector<Pose>& parts) override {
        const Vec place = m_session.enemies.place(v.target);
        if (v.crate) {
            parts = {m_session.world.pose(m_session.world.address(v.target.slot))};
            hit_crates(place);
            return true;
        }
        // The framework notes whose kill it will be from the hit. Held still, the enemy never reads it.
        if (!m_session.post(m_weapon, place, {v.target.slot, kSplashHit, damage, {0.0f, 0.0f, 1.0f}}) ||
            !m_session.enemies.seize(v.target)) {
            return false;
        }
        parts = m_session.enemies.poses(v.target);
        return true;
    }

    bool put(const Victim& v, const std::vector<Pose>& parts) override {
        return v.crate ? m_crates.put(v.target, parts[0]) : m_session.enemies.put(v.target, parts);
    }

    void swallow(const Victim& v, Vec middle) override {
        m_looks.swallowed(middle);
        play(Noise::Swallow, middle);
        if (v.crate) {
            m_crates.swallow(v.target);
            return;
        }
        m_session.enemies.tint(v.target, 0, 0.0f);  // out of sight
        m_session.enemies.finish(v.target);
        m_swallowed.push_back({v.target, kSettleTicks});
    }

    std::vector<Target> strikeable(Vec centre, float reach) override {
        std::vector<Target> all;
        for (const Body& b : m_session.world.bodies()) {
            if ((!b.enemy && !b.breakable) || length(b.centre - centre) > reach + b.radius) continue;
            const std::uint32_t at = m_session.world.address(b.slot), record = m_session.world.target_record(at);
            const Target target = {b.slot, m_session.world.identity(at)};
            if (record == 0 || m_session.world.still(at) || m_crates.inferno(target)) continue;
            if (m_session.mod.memory().read<float>(record) > 0.0f) all.push_back(target);
        }
        return all;
    }

    bool aim(Target target, Vec& at) override { return m_session.world.aim(target, at); }

    void strike(Target target, Vec from, Vec way, float damage) override {
        // One that a hole has by now cannot be hurt any more.
        if (m_session.world.still(m_session.world.address(target.slot))) return;
        // As RAC2's own lightning hits. RAC3's 0x410000 has a mark RAC2's weapons do not use.
        m_session.post(m_weapon, from, {target.slot, kSplashHit, damage, way});
    }

    void spark(const Glint& glint) override { m_session.particles.add(glint); }

    void leave_level() override {
        m_rifts.clear();
        m_bolts.clear();
        m_crates.clear();
        m_swallowed.clear();
        m_looks.clear();
        hush();
        for (Light& l : m_lights) l.light.forget();
        m_lights.clear();
        m_motion.put_away();
        m_flash = false;
        m_glow_prop.restart();
    }
    void enter_level() override {
        m_bolt_art.look();
        m_quads.restart();
    }

    void idle() override {
        if (!gun_shown()) m_glow_prop.hide(m_session.mod);
        if (m_session.mod.play_status().phase != OPENRAC_PLAY_MENU) hush();
    }

    void tick() override {
        settle();
        const std::size_t now = level();
        const float damage = m_balance->damage[now - 1];
        m_rifts.tick(m_session.hero.position(), m_session.world, damage, *this, [this](const Rift& r) {
            if (r.pushed_out) play(Noise::Close, r.position);
        });
        m_bolts.tick(m_rifts.all(), now == kLevels, damage, bolt_shape(m_session.pal()), *this);
        const View& view = m_session.view;
        m_looks.begin({view.eye, view.forward, view.up, m_session.hero.up()},
                      [this](Vec at) { return m_quads.on_screen(at); });
        // Without a camera nothing can face it.
        if (m_quads.ready() && length(view.up) > 0.5f) {
            m_looks.draw(m_rifts.all(), m_session.world);
            tick_gun();
        }
        m_quads.seen(m_looks.quads());
        m_flash = false;
        tick_places();
        m_bolt_art.tick(!m_bolts.all().empty());
    }

    bool drawing() const override { return !m_looks.quads().empty() || !m_bolts.all().empty(); }
    void draw() override {
        m_quads.draw(m_looks.quads());
        m_bolt_art.draw(m_bolts.all());
    }

private:
    struct Swallowed {
        Target enemy;
        int ticks;
    };
    struct Light {
        std::uint32_t id;
        bool here;
        GameLight light;
    };
    struct Hum {
        std::uint32_t id;
        bool here;
        std::uint32_t voice;
    };
    static constexpr int kSettleTicks = 3;
    static constexpr std::uint32_t kCrateHit = 0x10000;  // RAC3's

    // Its upgrade level now, 1 to 5, which counts for holes that are open already too.
    std::size_t level() const {
        orw_weapon_info info{};
        info.size = sizeof info;
        const bool known = m_session.framework->info(m_weapon, &info) == ORW_OK;
        return std::clamp<std::size_t>(known ? info.level : 1, 1, kLevels);
    }

    // Logs the health of each kind of enemy a hole comes near, to set RAC2 mode's damage by: once for
    // each class and level of the game.
    void note(std::uint32_t moby, float damage) {
        const std::uint32_t record = m_session.world.target_record(moby);
        if (record == 0) return;
        const openrac::Memory memory = m_session.mod.memory();
        const int kind = memory.read<std::int16_t>(moby + 0xAA), level = m_session.mod.play_status().level;
        if (!m_noted.insert({level, kind}).second) return;
        // Its record has its full health at +4 (moby_scale_by_difficulty, func_L00_002E3BA0).
        m_session.mod.info("Rift Inducer balance: level " + std::to_string(level) + ", enemy class " + std::to_string(kind) + " has " +
                           std::to_string(memory.read<std::int16_t>(record + 4)) + " health, " +
                           std::to_string(static_cast<int>(memory.read<float>(record))) + " left; a hole takes up to " +
                           std::to_string(static_cast<int>(damage)));
    }

    // RAC3's hit of 1 on what is within 1 of the crate it takes. Only crates are hit here.
    void hit_crates(Vec place) {
        for (const Body& b : m_session.world.bodies()) {
            if (!b.breakable || length(b.centre - place) > 1.0f + b.radius) continue;
            m_session.post(m_weapon, place, {b.slot, kCrateHit, 1.0f, {0.0f, 0.0f, 1.0f}});
        }
    }

    // One the game keeps for another use looks as it did, some ticks later.
    void settle() {
        std::vector<Swallowed> left;
        for (Swallowed s : m_swallowed) {
            if (--s.ticks > 0) {
                left.push_back(s);
            } else {
                m_session.enemies.settle(s.enemy);
            }
        }
        m_swallowed = std::move(left);
    }

    void play(Noise noise, Vec from) { m_sounds.play(m_session.mod, static_cast<std::size_t>(noise), from, m_session.view.eye); }

    // Whether the framework has the gun's model in his hand.
    bool gun_shown() const {
        float frame[16];
        return m_session.framework->model_frame(m_weapon, frame) == ORW_OK;
    }

    // The gun's movements, its glow and the flash at its muzzle.
    void tick_gun() {
        const openrac::Mod& mod = m_session.mod;
        orw_weapon_info info{};
        info.size = sizeof info;
        Vec from, along;
        const bool held = m_session.framework->info(m_weapon, &info) == ORW_OK && info.in_hand != 0 && info.level >= 1 &&
                          info.level <= m_guns.size() && m_session.hero.muzzle(m_muzzle, from, along);
        if (!held) {
            m_motion.put_away();
            m_glow_prop.hide(mod);
            return;
        }
        const std::size_t now = info.level - 1;
        const Gun& gun = m_guns[now];
        const std::int32_t drawn = m_session.hero.drawn();
        const auto pose = m_motion.tick(gun, m_session.seconds, static_cast<float>(drawn) * m_session.seconds);
        const float glow = m_glow.tick(drawn, now);
        const bool shown = !gun.model.empty() && m_session.framework->model_animate(m_weapon, pose.clip, pose.seconds, 0) == ORW_OK;
        if (shown) {
            // Its model is as bright as OpenRAC goes, 255.
            m_glow_prop.show(mod, gun.glow, gun.scale, glow / 255.0f, pose.clip, pose.seconds);
        } else {
            m_glow_prop.hide(mod);
        }
        Vec middle, ahead, above;
        m_session.hero.muzzle({}, middle, along);
        m_session.hero.muzzle({0.0f, -1.0f, 0.0f}, ahead, along);
        m_session.hero.muzzle({0.0f, 0.0f, 1.0f}, above, along);
        ahead = ahead - middle, above = above - middle;
        if (m_flash) m_looks.muzzle(from, unit(ahead), unit(above, {0.0f, 0.0f, 1.0f}), m_session.hero.aim());
        if (shown && now + 1 == kLevels && m_glow.lit(drawn)) m_looks.gun_glow(middle + ahead * 0.5f, glow);
    }

    // A light for each shot that flies and a sound for each open hole. Theirs end with them.
    void tick_places() {
        const openrac::Mod& mod = m_session.mod;
        for (Light& l : m_lights) l.here = false;
        for (Hum& h : m_hums) h.here = false;
        for (const Rift& r : m_rifts.all()) {
            if (r.flying()) {
                Light& l = kept(m_lights, r.id, [&] { return Light{r.id, true, GameLight(mod)}; });
                l.light.shine(r.position, 5.0f, 0.45f, 0.2f, 1.0f);
            } else if (r.state != Rift::State::Opening) {
                Hum& h = kept(m_hums, r.id, [&] { return Hum{r.id, true, 0}; });
                m_sounds.hold(mod, static_cast<std::size_t>(Noise::Open), r.position, m_session.view.eye, h.voice);
            }
        }
        for (Light& l : m_lights) {
            if (!l.here) l.light.out();
        }
        for (Hum& h : m_hums) {
            if (!h.here) Sounds::stop(mod, h.voice);
        }
        const auto left = [](const auto& x) { return !x.here; };
        m_lights.remove_if(left);
        m_hums.remove_if(left);
    }

    void hush() {
        for (Hum& h : m_hums) Sounds::stop(m_session.mod, h.voice);
        m_hums.clear();
    }

    // The one of `all` for hole or shot `id`, made when it is not there yet.
    template <class T, class Make>
    static T& kept(std::list<T>& all, std::uint32_t id, Make make) {
        for (T& t : all) {
            if (t.id != id) continue;
            t.here = true;
            return t;
        }
        all.push_back(make());
        return all.back();
    }

    Session& m_session;
    std::set<std::pair<int, int>> m_noted;  // level of the game, class
    std::uint32_t m_weapon = 0;  // the framework's handle
    const Balance* m_balance = nullptr;
    Rifts m_rifts;
    Crates m_crates;
    std::vector<Swallowed> m_swallowed;
    Bolts m_bolts;
    LightningArt m_bolt_art;
    GameQuads m_quads;
    Looks m_looks;
    Sounds m_sounds;
    std::list<Light> m_lights;  // one of a shot each
    std::list<Hum> m_hums;      // one of a hole each
    std::vector<Gun> m_guns;
    GunMotion m_motion;
    GunGlow m_glow;
    HeldProp m_glow_prop;
    Vec m_muzzle = {0.0f, -0.7f, 0.0f};  // in the gun's own axes
    bool m_flash = false;                // a shot left in this tick
};

}  // namespace rac3::rift_inducer
