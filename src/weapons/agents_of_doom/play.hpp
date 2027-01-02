// SPDX-License-Identifier: GPL-3.0-or-later
// The Agents of Doom in the running game: what they walk on, whom they see and hurt there, the glove in hand, and how all
// of it looks and sounds.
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
#include "shared/bounce.hpp"
#include "shared/game_bounce.hpp"
#include "shared/game_function.hpp"
#include "shared/game_quads.hpp"
#include "shared/landing.hpp"
#include "shared/repeat_hits.hpp"
#include "shared/session.hpp"
#include "shared/shapes.hpp"
#include "shared/sounds.hpp"
#include "shared/weapon.hpp"
#include "weapons/agents_of_doom/agents.hpp"
#include "weapons/agents_of_doom/agents_of_doom.hpp"
#include "weapons/agents_of_doom/assets.hpp"
#include "weapons/agents_of_doom/looks.hpp"
#include "weapons/agents_of_doom/parts.hpp"

namespace rac3::agents_of_doom {

class Play final : public Game, public Field, public Weapon {
public:
    explicit Play(Session& session)
        : m_session(session), m_pace{session.pal()}, m_thrower(m_pace), m_agents(m_pace, m_parts), m_hits(m_pace.ticks(10)),
          m_bounce(session.mod, session.hero), m_looks(m_pace), m_blasts(session.particles), m_quads(session.mod),
          // cancel_hero_item_animation.
          m_stop_pose(find_function<StopPose>(session.mod, "func_L00_002AF7D0", "func_L00_002AF848", "L00_002AF6C0")) {}

    // Registers it with the framework, drawn and heard with `assets`. Returns ORW_OK or ORW_E_*.
    std::int32_t add(BalanceMode mode, const Assets& assets) {
        m_balance = &balance(mode);
        m_moves = assets.moves;
        m_parts.use(assets.parts);
        for (std::size_t i = 0; i < kBodies; ++i) m_bodies[i].use(assets.agents[i]);
        m_pods.use(assets.pod), m_rockets.use(assets.rocket);
        for (const Sound& s : assets.sounds) m_sounds.add(m_session.mod, s.files, s.range);
        if (!m_quads.use(assets.pictures)) {
            m_session.mod.info("Agents of Doom effects: RAC3's pictures are too large, so this mod's own are used");
            m_quads.use(own_pictures());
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
        if (!like && !m_told) m_told = true, mod.info("Agents of Doom: held as a gun, as the Bomb Glove's movements were not found");
    }
    void hold_firing_pose() override { m_session.hero.hold_firing_pose(); }
    bool may_fire() override { return m_session.hero.may_fire(); }
    bool aiming() override { return m_session.hero.in_first_person(); }
    bool hand(Vec& from) override {
        Vec along;
        return m_session.hero.muzzle({}, from, along);
    }
    Vec place() override { return m_session.hero.position(); }
    Vec aim() override { return m_session.hero.aim(); }
    std::size_t out() override { return m_agents.out(); }

    void show_landing(Vec from, Vec velocity, float gravity) override {
        m_marked = find_landing(
            from, velocity, gravity, m_session.view.eye,
            [&](Vec a, Vec b, Contact& contact) { return m_session.world.shot(a, b, contact); }, m_mark, m_mark_normal);
    }
    void swing() override { m_session.start_firing_pose(); }
    void stop_swinging() override {
        if (m_stop_pose != nullptr) m_stop_pose();
    }
    bool spend() override { return m_session.framework->shoot(m_weapon) == ORW_OK; }
    bool deploy(std::size_t level) override { return m_agents.deploy(level, master(), *this); }
    void throw_pod(Vec from, Vec velocity) override { m_agents.throw_pod(from, velocity); }
    void click(Vec from) override { noise(Noise::Empty, from); }

    // ---- for the agents ----

    bool meets(Vec from, Vec to, float radius, Contact& contact) override {
        if (m_session.world.shot(from, to, contact)) return true;
        const Swept ball = m_bounce.sweep({from, to, to - from, radius, 1.0f, 0});
        if (!ball.hit) return false;
        contact = {ball.at, ball.moby, ball.normal};
        return true;
    }
    bool wall(Vec from, Vec to, Contact& contact) override { return m_session.world.wall(from, to, contact); }
    bool clear(Vec from, Vec to, Target past) override {
        Contact met;
        return !m_session.world.shot_past(from, to, past, met) || met.moby == past.slot;
    }

    const std::vector<Foe>& foes() override {
        if (m_looked) return m_foes;
        m_looked = true;
        m_foes.clear();
        for (const Candidate& c : m_session.world.candidates()) {
            if (c.breakable) continue;
            const std::uint32_t at = m_session.world.address(c.target.slot);
            if (at == 0 || m_session.world.still(at)) continue;
            m_foes.push_back({c.target, m_session.world.pose(at).place, c.aim, c.radius, m_session.world.vec(at) * (1.0f / 1024.0f)});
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
    bool in_view(Vec at) override {
        const Vec way = at - m_session.view.eye;
        return dot(unit(way), m_session.view.forward) > 0.7f;
    }

    void hurt(Vec centre, float reach, int direct, float damage, Vec way) override {
        const auto hit = [&](int slot, std::uint32_t kind) {
            // One that a weapon has taken out of the game cannot be hurt any more.
            const std::uint32_t at = m_session.world.address(slot);
            if (at != 0 && !m_session.world.still(at)) m_session.post(m_weapon, centre, {slot, kind, damage, way});
        };
        if (direct >= 0) hit(direct, kDirectHit);
        if (reach <= 0.0f) return;
        for (const Body& b : m_session.world.bodies()) {
            if (b.slot != direct && length(b.centre - centre) <= reach + b.radius) hit(b.slot, kSplashHit);
        }
    }
    void blast(Vec centre, float reach, float damage) override {
        for (const Body& b : m_session.world.bodies()) {
            if (length(b.centre - centre) <= reach + b.radius) m_hits.add(b, damage, centre, unit(b.centre - centre, {0.0f, 0.0f, 1.0f}));
        }
    }

    void noise(Noise noise, Vec at) override {
        m_sounds.play(m_session.mod, static_cast<std::size_t>(clip_of(noise)), at, m_session.view.eye);
    }

    // ---- for the mod ----

    void leave_level() override {
        m_agents.clear();
        m_thrower.put_away();
        m_hits.clear();
        m_looks.clear();
        m_blasts.clear();
        m_foes.clear();
        m_marked = m_looked = false;
        for (Body3D& b : m_bodies) b.shapes->forget();
        m_pods.shapes->forget(), m_rockets.shapes->forget();
        Sounds::stop(m_session.mod, m_jets);
    }
    void enter_level() override {
        for (Body3D& b : m_bodies) b.shapes->restart(m_session.mod);
        m_pods.shapes->restart(m_session.mod), m_rockets.shapes->restart(m_session.mod);
        m_quads.restart();
    }

    void idle() override { Sounds::stop(m_session.mod, m_jets); }

    void tick() override {
        orw_weapon_info info{};
        info.size = sizeof info;
        const bool known = m_session.framework->info(m_weapon, &info) == ORW_OK, held = known && info.in_hand != 0;
        const std::size_t level = std::clamp<std::size_t>(known ? info.level : 1, 1, kLevels) - 1;
        if (!held) m_thrower.put_away(), m_marked = false;

        m_looked = false;
        m_agents.step(level, *m_balance, master(), *this);
        m_hits.age();
        m_hits.post([this](int slot) { const std::uint32_t at = m_session.world.address(slot); return at != 0 ? m_session.world.identity(at) : 0u; },
                    [this](const Body& victim, float damage, Vec from, Vec push) {
                        const std::uint32_t at = m_session.world.address(victim.slot);
                        if (at != 0 && !m_session.world.still(at)) m_session.post(m_weapon, from, {victim.slot, kSplashHit, damage, push});
                    });
        show();
        sound();

        const View& view = m_session.view;
        // Without a camera nothing can face it.
        if (m_quads.ready() && length(view.up) > 0.5f) make_looks();
        m_blasts.tick(view.eye);
        m_quads.seen(m_looks.quads());
        // Marked anew each tick the glove is in hand.
        m_marked = false;
    }

    bool drawing() const override { return !m_looks.quads().empty(); }
    void draw() override { m_quads.draw(m_looks.quads()); }

private:
    using StopPose = void (*)();
    struct Body3D {
        std::unique_ptr<Shapes> shapes;
        float scale = 1.0f;
        void use(const Shape& s) { shapes = std::make_unique<Shapes>(s.mesh), scale = s.scale; }
    };

    Master master() const {
        const Hero& hero = m_session.hero;
        return {hero.position(), hero.forward(), hero.side(), hero.up()};
    }

    void show() {
        const openrac::Mod& mod = m_session.mod;
        for (Body3D& b : m_bodies) b.shapes->begin();
        for (const Agent& a : m_agents.agents()) {
            Body3D& b = m_bodies[body_of(a.level)];
            const float c = std::cos(a.body.heading) * b.scale, s = std::sin(a.body.heading) * b.scale;
            b.shapes->show(mod, a.id, a.body.at, {c, s, 0.0f}, {-s, c, 0.0f}, {0.0f, 0.0f, b.scale}, std::clamp(static_cast<float>(a.opacity) / 128.0f, 0.0f, 1.0f));
            if (m_moves) b.shapes->move(mod, a.id, static_cast<int>(a.move), a.moved / 60.0f);
        }
        for (Body3D& b : m_bodies) b.shapes->end(mod);

        m_pods.shapes->begin();
        for (const Pod& p : m_agents.pods()) m_pods.shapes->show(mod, p.id, p.at, p.x * m_pods.scale, p.y * m_pods.scale, p.z * m_pods.scale);
        m_pods.shapes->end(mod);

        m_rockets.shapes->begin();
        for (const Rocket& r : m_agents.shots().rockets()) {
            const Vec x = unit(r.way, {1.0f, 0.0f, 0.0f}), y = unit(cross({0.0f, 0.0f, 1.0f}, x), {0.0f, 1.0f, 0.0f}), z = cross(x, y);
            m_rockets.shapes->show(mod, r.id, r.at, x * m_rockets.scale, y * m_rockets.scale, z * m_rockets.scale);
        }
        m_rockets.shapes->end(mod);
    }

    // The nearest agent in the air is the one that is heard.
    void sound() {
        const Vec ear = m_session.view.eye;
        const Agent* near = nullptr;
        for (const Agent& a : m_agents.agents()) {
            if (a.flying() && (near == nullptr || length(a.body.at - ear) < length(near->body.at - ear))) near = &a;
        }
        if (near != nullptr) {
            m_sounds.hold(m_session.mod, static_cast<std::size_t>(Clip::Jets), near->body.at, ear, m_jets);
        } else {
            Sounds::stop(m_session.mod, m_jets);
        }
    }

    void make_looks() {
        const View& view = m_session.view;
        const Looks::Ground ground = [this](Vec from, float down, Vec& at, Vec& normal) {
            Contact below;
            if (!m_session.world.wall(from, from - Vec{0.0f, 0.0f, down}, below)) return false;
            at = below.point, normal = unit(below.normal, {0.0f, 0.0f, 1.0f});
            return true;
        };
        m_looks.start({view.eye, view.forward, view.up});
        m_looks.agents(m_agents, ground, m_blasts, m_session.particles);
        // Red where a pod would not open.
        if (m_marked) m_looks.landing(m_mark, m_mark_normal, m_mark_normal.z > 0.9f && !hazard(m_mark));
        m_looks.finish();
    }

    Session& m_session;
    std::uint32_t m_weapon = 0;  // the framework's handle
    const Balance* m_balance = nullptr;
    Pace m_pace;
    Thrower m_thrower;
    PartPlaces m_parts;
    Agents m_agents;
    RepeatHits m_hits;
    GameBounce m_bounce;
    Looks m_looks;
    Blasts m_blasts;
    GameQuads m_quads;
    Sounds m_sounds;
    StopPose m_stop_pose = nullptr;
    std::array<Body3D, kBodies> m_bodies;
    Body3D m_pods, m_rockets;
    std::vector<Foe> m_foes;
    bool m_looked = false, m_moves = false, m_marked = false, m_told = false;
    Vec m_mark, m_mark_normal;
    std::uint32_t m_jets = 0;  // the voice
};

}  // namespace rac3::agents_of_doom
