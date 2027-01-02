// SPDX-License-Identifier: GPL-3.0-or-later
// The Qwack-O-Ray in the running game: whom its ray may turn there, the ducks, the gun in hand, and how all of it looks and
// sounds.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "shared/blast.hpp"
#include "shared/game_bounce.hpp"
#include "shared/game_quads.hpp"
#include "shared/held_prop.hpp"
#include "shared/markers.hpp"
#include "shared/repeat_hits.hpp"
#include "shared/session.hpp"
#include "shared/shapes.hpp"
#include "shared/sounds.hpp"
#include "shared/weapon.hpp"
#include "weapons/qwack_o_ray/assets.hpp"
#include "weapons/qwack_o_ray/beam.hpp"
#include "weapons/qwack_o_ray/flock.hpp"
#include "weapons/qwack_o_ray/gauge.hpp"
#include "weapons/qwack_o_ray/gun.hpp"
#include "weapons/qwack_o_ray/looks.hpp"
#include "weapons/qwack_o_ray/parts.hpp"
#include "weapons/qwack_o_ray/qwack_o_ray.hpp"
#include "weapons/qwack_o_ray/ray.hpp"

namespace rac3::qwack_o_ray {

class Play final : public Game, public Field, public Weapon {
public:
    explicit Play(Session& session)
        : m_session(session), m_pace{session.pal()}, m_beam(m_pace), m_flock(m_pace), m_hits(m_pace.ticks(10)), m_bounce(session.mod, session.hero),
          m_looks(m_pace), m_blasts(session.particles), m_quads(session.mod), m_glow(m_pace), m_gauge(m_pace) {}

    // Registers it with the framework, drawn and heard with `assets`. Returns ORW_OK or ORW_E_*.
    std::int32_t add(BalanceMode mode, const Assets& assets) {
        m_balance = &balance(mode);
        m_guns = assets.guns;
        m_points.use(assets.points);
        for (std::size_t i = 0; i < kBodies; ++i) m_ducks[i].use(assets.ducks[i]);
        m_eggs.use(assets.egg), m_feathers.use(assets.feather);
        for (const Sound& s : assets.sounds) m_sounds.add(m_session.mod, {s.file}, s.range);
        if (!m_quads.use(assets.pictures)) {
            m_session.mod.info("Qwack-O-Ray effects: RAC3's pictures are too large, so this mod's own are used");
            if (!m_quads.use(own_pictures())) m_session.mod.error("the Qwack-O-Ray's effects will not be seen: there is no room for their pictures");
        }
        return register_weapon(*m_session.framework, mode, assets, *this, m_beam, m_weapon);
    }

    // ---- for the trigger ----

    bool playing() override { return m_session.playing(); }
    void hide_stock_targeting() override { m_session.hero.hold_lancer_targeting(); }
    bool may_fire() override { return m_session.hero.may_fire(); }
    bool aiming() override { return m_session.hero.in_first_person(); }

    bool pick(Target on, Pick& best) override {
        Vec from, along;
        Contact met;
        const Hero& hero = m_session.hero;
        if (!m_session.muzzle(kMuzzle, from, along) || m_session.world.wall(hero.ahead(0.0f, 0.0f), from, met)) return false;
        std::vector<Pick> all;
        std::vector<Candidate> seen;
        for (const Candidate& c : m_session.world.candidates()) {
            if (c.breakable) continue;
            const std::uint32_t at = m_session.world.address(c.target.slot);
            if (at == 0 || m_session.world.still(at)) continue;
            // An enemy of several parts is its leader.
            const Target whole = m_session.enemies.whole(c.target.slot);
            const std::uint32_t leader = whole ? m_session.world.address(whole.slot) : 0;
            if (leader == 0 || m_session.world.still(leader) || m_session.enemies.immune(whole)) continue;
            const std::uint32_t record = m_session.world.target_record(leader);
            if (record == 0) continue;
            const openrac::Memory memory = m_session.mod.memory();
            const float health = memory.read<float>(record);
            if (!(health > 0.0f)) continue;
            // Its full health is at +4 (moby_scale_by_difficulty, func_L00_002E3BA0).
            all.push_back({whole, c.aim, c.radius, health, static_cast<float>(memory.read<std::int16_t>(record + 4)), m_session.enemies.place(whole)});
            seen.push_back(c);
        }
        const Pick* const one = choose(from, along, hero.forward(), all, on, [&](const Pick& p) { return m_session.world.sees(from, seen[static_cast<std::size_t>(&p - all.data())]); });
        if (one == nullptr) return false;
        best = *one;
        return true;
    }

    bool alive(Target target) override {
        Vec aim;
        return follow(target, aim);
    }

    void shine(Target target, float left, std::size_t level) override {
        Vec from, along;
        if (!m_session.muzzle(kMuzzle, from, along)) return;
        if (!m_ray.on()) m_session.start_firing_pose();
        m_session.hero.hold_firing_pose();
        const std::uint32_t gun = m_session.hero.held_gun();
        m_muzzle = from;
        m_barrel = m_session.hero.in_first_person() || gun == 0 ? along : unit(m_session.world.vec(gun + 0xD0) * -1.0f, along);
        Vec place;
        m_locked = target && follow(target, m_target_aim);
        m_marked.clear();
        Vec end = from + along * kRange;
        if (m_locked) {
            place = end = m_session.enemies.place(target);
            if (!m_session.hero.in_first_person()) m_marked.push_back({target, m_target_aim, 1.0f, false});
        } else {
            Contact met;
            if (m_session.world.shot(from, end, met)) end = met.point;
        }
        // RAC3 measures it along the ground.
        const Vec way = end - from, up = m_session.hero.up();
        m_ray.shine(from, m_barrel, std::max(0.5f, length(way - up * dot(way, up))), m_locked ? &place : nullptr, level + 1 == kLevels, m_pace.pal);
        m_left = left;
        m_shining = true;
    }

    void turn_into_a_duck(Target target, std::size_t level) override {
        const std::uint32_t at = m_session.world.address(target.slot), record = at != 0 ? m_session.world.target_record(at) : 0;
        if (record == 0) return;
        const Vec place = m_session.enemies.place(target);
        const float health = m_session.mod.memory().read<float>(record);
        // The framework notes whose kill it will be from the hit. Held still, the enemy never reads it. One that cannot be
        // held dies of it.
        m_session.post(m_weapon, place + Vec{0.0f, 0.0f, 0.5f}, {target.slot, kSplashHit, health + 1.0f, {0.0f, 0.0f, 1.0f}});
        if (m_session.enemies.seize(target)) {
            m_session.enemies.tint(target, 0, 0.0f);  // out of sight
            m_turning.push_back({target, kFinishTicks + kSettleTicks});
        }
        m_flock.hatch(place, level, *this);
        noise(level + 1 == kLevels ? Clip::LastTurn : Clip::Turn, m_muzzle);
    }

    // ---- for the ducks ----

    bool meets(Vec from, Vec to, Contact& contact) override { return m_session.world.shot(from, to, contact); }
    bool wall(Vec from, Vec to, Contact& contact) override { return m_session.world.wall(from, to, contact); }
    Swept sweep(const Sweep& ball) override { return m_bounce.sweep(ball); }

    const std::vector<Foe>& foes() override {
        if (m_looked) return m_foes;
        m_looked = true;
        m_foes.clear();
        for (const Candidate& c : m_session.world.candidates()) {
            const std::uint32_t at = m_session.world.address(c.target.slot);
            if (at == 0 || m_session.world.still(at)) continue;
            m_foes.push_back({c.target, m_session.world.pose(at).place, c.aim, c.radius, m_session.world.vec(at) * (1.0f / 1024.0f), c.breakable});
        }
        return m_foes;
    }

    bool follow(Target target, Vec& at) override {
        const std::uint32_t moby = m_session.world.address(target.slot);
        if (moby == 0 || m_session.world.still(moby)) return false;
        const std::uint32_t record = m_session.world.target_record(moby);
        return record != 0 && m_session.mod.memory().read<float>(record) > 0.0f && m_session.world.aim(target, at);
    }

    bool hazard(Vec at) override {
        const Vec up = {0.0f, 0.0f, 0.5f};
        const Swept ball = m_bounce.sweep({at + up, at - up, up * -2.0f, 0.1f, 1.0f, 0});
        return ball.hit && material_class(ball.surface) != 0;
    }

    void hurt(int slot, float damage, Vec from, Vec way) override {
        // One that a weapon has taken out of the game cannot be hurt any more.
        const std::uint32_t at = m_session.world.address(slot);
        if (at != 0 && !m_session.world.still(at)) m_session.post(m_weapon, from, {slot, kSplashHit, damage, way});
    }
    void hurt_around(Vec centre, float reach, float damage) override {
        for (const Body& b : m_session.world.bodies()) {
            if (reaches(b, centre, reach)) hurt(b.slot, damage, centre, unit(b.centre - centre, {0.0f, 0.0f, 1.0f}));
        }
    }
    void peck(Vec centre, float reach, float damage) override {
        for (const Body& b : m_session.world.bodies()) {
            if (reaches(b, centre, reach)) m_hits.add(b, damage, centre, unit(b.centre - centre, {0.0f, 0.0f, 1.0f}));
        }
    }

    void cry(Cry cry, bool strong, Vec at) override {
        switch (cry) {
        case Cry::Quack: return noise(strong ? Clip::RunnerQuack : Clip::Quack, at);
        case Cry::Ends: return noise(strong ? Clip::RunnerEnds : Clip::Ends, at);
        case Cry::Bounce: return noise(Clip::Bounce, at);
        case Cry::Burst: return noise(Clip::Burst, at);
        case Cry::Peck: return noise(Clip::Peck, at);
        }
    }

    // ---- for the mod ----

    void leave_level() override {
        m_flock.clear();
        m_beam.put_away();
        m_ray.stop();
        m_hits.clear();
        m_turning.clear();
        m_looks.clear();
        m_blasts.clear();
        m_foes.clear();
        m_marked.clear();
        m_shining = m_locked = m_looked = false;
        m_motion.put_away();
        m_gauge.hide();
        for (Body3D& b : m_ducks) b.shapes->forget();
        m_eggs.shapes->forget(), m_feathers.shapes->forget();
        m_glow_prop.restart();
        Sounds::stop(m_session.mod, m_loop);
    }
    void enter_level() override {
        for (Body3D& b : m_ducks) b.shapes->restart(m_session.mod);
        m_eggs.shapes->restart(m_session.mod), m_feathers.shapes->restart(m_session.mod);
        m_markers.restart(m_session.mod);
        m_quads.restart();
    }

    void idle() override {
        Sounds::stop(m_session.mod, m_loop);
        m_shining = false;
        m_marked.clear();
        m_gauge.hide();
        float frame[16];
        if (m_session.framework->model_frame(m_weapon, frame) != ORW_OK) m_glow_prop.hide(m_session.mod);
    }

    void tick() override {
        orw_weapon_info info{};
        info.size = sizeof info;
        const bool known = m_session.framework->info(m_weapon, &info) == ORW_OK, held = known && info.in_hand != 0;
        const std::size_t level = std::clamp<std::size_t>(known ? info.level : 1, 1, kLevels) - 1;
        if (!held) m_beam.put_away(), m_shining = false;
        if (!m_shining) m_ray.stop(), m_locked = false, m_marked.clear();

        turn();
        m_looked = false;
        const Hero& hero = m_session.hero;
        m_flock.step(level, *m_balance, {hero.position(), hero.forward(), hero.side(), hero.up(), hero.in_first_person()}, *this);
        m_hits.age();
        m_hits.post([this](int slot) { const std::uint32_t at = m_session.world.address(slot); return at != 0 ? m_session.world.identity(at) : 0u; },
                    [this](const Body& victim, float damage, Vec from, Vec push) { hurt(victim.slot, damage, from, push); });
        tick_gun(held, level);
        sound(level);

        const View& view = m_session.view;
        m_markers.draw(m_session.mod, m_session.camera, m_marked, m_session.seconds);
        // Without a camera nothing can face it.
        if (m_quads.ready() && length(view.up) > 0.5f) make_looks(level);
        m_flock.forget_events();
        show(level);
        m_blasts.tick(view.eye);
        m_quads.seen(m_looks.quads());
        m_gauge.tick(m_shining, m_left);
        // Said anew each tick it shines.
        m_shining = false;
        m_marked.clear();
    }

    bool drawing() const override { return !m_looks.quads().empty(); }
    void draw() override { m_quads.draw(m_looks.quads()); }

    void draw_over(const openrac_overlay& overlay) const override {
        for (const Gauge::Part& p : m_gauge.parts()) overlay.rect(overlay.context, p.x, p.y, p.width, p.height, p.colour);
        const float flash = m_blasts.flash();
        if (flash <= 0.0f || !openrac::overlay_set_blend(&overlay, OPENRAC_OVERLAY_BLEND_ADD)) return;
        overlay.rect(overlay.context, 0.0f, 0.0f, 512.0f, 448.0f, 0xFFFFFF00u | static_cast<std::uint32_t>(std::lround(std::min(flash, 1.0f) * 255.0f)));
    }

private:
    struct Body3D {
        std::unique_ptr<Shapes> shapes;
        float scale = 1.0f;
        bool moves = false;
        void use(const Shape& s) { shapes = std::make_unique<Shapes>(s.mesh), scale = s.scale, moves = s.moves; }
    };
    // An enemy on its way out of the level.
    struct Turning {
        Target enemy;
        int ticks;
    };
    static constexpr Vec kMuzzle = {0.21f, -0.6f, 0.0f};  // in the gun's own axes (qwack_update)
    static constexpr int kFinishTicks = 2, kSettleTicks = 3;

    void noise(Clip clip, Vec at) { m_sounds.play(m_session.mod, static_cast<std::size_t>(clip), at, m_session.view.eye); }
    static bool reaches(const Body& b, Vec centre, float reach) { return (b.enemy || b.breakable) && length(b.centre - centre) <= reach + b.radius; }

    // It is gone from the game, with its XP and bolts. One the game keeps for another use looks as it did some ticks later.
    void turn() {
        std::vector<Turning> left;
        for (Turning t : m_turning) {
            --t.ticks;
            if (t.ticks == kSettleTicks) m_session.enemies.finish(t.enemy);
            if (t.ticks > 0) {
                left.push_back(t);
            } else {
                m_session.enemies.settle(t.enemy);
            }
        }
        m_turning = std::move(left);
    }

    void show(std::size_t level) {
        const openrac::Mod& mod = m_session.mod;
        for (Body3D& b : m_ducks) b.shapes->begin();
        for (const Duck& d : m_flock.ducks()) {
            Body3D& b = m_ducks[body_of(d.kind, level)];
            const float c = std::cos(d.heading) * b.scale, s = std::sin(d.heading) * b.scale;
            b.shapes->show(mod, d.id, d.at, {c, s, 0.0f}, {-s, c, 0.0f}, {0.0f, 0.0f, b.scale});
            if (b.moves) b.shapes->move(mod, d.id, d.clip, d.moved / 60.0f);
        }
        for (Body3D& b : m_ducks) b.shapes->end(mod);

        m_eggs.shapes->begin();
        for (const Egg& e : m_flock.eggs()) m_eggs.shapes->show(mod, e.id, e.at, e.x * m_eggs.scale, e.y * m_eggs.scale, e.z * m_eggs.scale);
        m_eggs.shapes->end(mod);

        m_feathers.shapes->begin();
        constexpr Vec kYellow = {1.125f, 1.125f, 0.0f};  // 0x90, 0x90, 0
        for (const Feather& f : m_looks.feathers()) {
            m_feathers.shapes->show(mod, f.id, f.at, f.x * m_feathers.scale, f.y * m_feathers.scale, f.z * m_feathers.scale, std::min(f.opacity, 0.99f), kYellow);
        }
        m_feathers.shapes->end(mod);
    }

    void make_looks(std::size_t level) {
        const View& view = m_session.view;
        const Looks::Ground ground = [this](Vec from, float down, Vec& at, Vec& normal) {
            Contact below;
            if (!m_session.world.wall(from, from - Vec{0.0f, 0.0f, down}, below)) return false;
            at = below.point, normal = unit(below.normal, {0.0f, 0.0f, 1.0f});
            return true;
        };
        m_looks.start({view.eye, view.forward, view.up});
        if (m_shining) m_looks.ray(m_ray, m_muzzle, m_barrel, m_locked ? &m_target_aim : nullptr, level + 1 == kLevels);
        m_looks.flock(m_flock, m_points, level, ground, m_blasts);
        m_looks.finish();
    }

    void sound(std::size_t level) {
        const Clip clip = level + 1 == kLevels ? Clip::LastRay : Clip::Ray;
        if (!m_shining || clip != m_loop_clip) Sounds::stop(m_session.mod, m_loop);
        m_loop_clip = clip;
        if (m_shining) m_sounds.hold(m_session.mod, static_cast<std::size_t>(clip), m_muzzle, m_session.view.eye, m_loop);
    }

    // The gun's movements and its glow.
    void tick_gun(bool held, std::size_t now) {
        if (!held || now >= m_guns.size() || m_guns[now].model.empty()) {
            m_motion.put_away();
            m_glow_prop.hide(m_session.mod);
            return;
        }
        const Gun& gun = m_guns[now];
        const std::int32_t drawn = m_session.hero.drawn();
        const auto pose = m_motion.tick(gun, m_session.seconds, static_cast<float>(drawn) * m_session.seconds, m_shining);
        const float glow = m_glow.tick(drawn);
        if (m_session.framework->model_animate(m_weapon, pose.clip, pose.seconds, 0) == ORW_OK && !gun.glow.empty()) {
            // Its model is as bright as OpenRAC goes, 255.
            m_glow_prop.show(m_session.mod, gun.glow, gun.scale, glow / 255.0f, pose.clip, pose.seconds);
        } else {
            m_glow_prop.hide(m_session.mod);
        }
    }

    Session& m_session;
    Pace m_pace;
    std::uint32_t m_weapon = 0;  // the framework's handle
    const Balance* m_balance = nullptr;
    Beam m_beam;
    Ray m_ray;
    Flock m_flock;
    RepeatHits m_hits;
    GameBounce m_bounce;
    Looks m_looks;
    Blasts m_blasts;
    GameQuads m_quads;
    Sounds m_sounds;
    Markers m_markers{"assets/marker.glb"};
    Points m_points;
    std::array<Body3D, kBodies> m_ducks;
    Body3D m_eggs, m_feathers;
    std::vector<Gun> m_guns;
    GunMotion m_motion;
    GunGlow m_glow;
    HeldProp m_glow_prop;
    Gauge m_gauge;
    std::vector<Turning> m_turning;
    std::vector<Foe> m_foes;
    std::vector<Candidate> m_marked;
    Vec m_muzzle, m_barrel, m_target_aim;
    float m_left = 1.0f;
    bool m_shining = false, m_locked = false;  // in this tick
    bool m_looked = false;
    std::uint32_t m_loop = 0;  // a voice
    Clip m_loop_clip = Clip::Ray;
};

}  // namespace rac3::qwack_o_ray
