// SPDX-License-Identifier: GPL-3.0-or-later
// The Infector in the running game: what its blobs meet and infect there, the infected, the gun in hand, and how all of
// it looks and sounds.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "shared/game_bounce.hpp"
#include "shared/game_quads.hpp"
#include "shared/held_prop.hpp"
#include "shared/landing.hpp"
#include "shared/session.hpp"
#include "shared/shapes.hpp"
#include "shared/sounds.hpp"
#include "shared/targeting.hpp"
#include "shared/weapon.hpp"
#include "weapons/infector/assets.hpp"
#include "weapons/infector/blobs.hpp"
#include "weapons/infector/gun.hpp"
#include "weapons/infector/infection.hpp"
#include "weapons/infector/infector.hpp"
#include "weapons/infector/looks.hpp"
#include "weapons/infector/turning.hpp"

namespace rac3::infector {

class Play final : public Game, public Field, public Ward, public Weapon {
public:
    explicit Play(Session& session)
        : m_session(session), m_shooter(session.pal()), m_blobs(session.pal()), m_infections(session.pal()),
          m_turning(session, m_infections), m_bounce(session.mod, session.hero), m_looks(Pace{session.pal()}), m_quads(session.mod),
          m_glow(Pace{session.pal()}) {}

    // Registers it with the framework, drawn and heard with `assets`. Returns ORW_OK or ORW_E_*.
    std::int32_t add(BalanceMode mode, const Assets& assets) {
        m_balance = &balance(mode);
        m_guns = assets.guns;
        m_blob = assets.blob;
        m_shapes = std::make_unique<Shapes>(m_blob.mesh);
        for (const Sound& s : assets.sounds) m_sounds.add(m_session.mod, s.files, s.range);
        if (!m_quads.use(assets.pictures)) {
            m_session.mod.info("Infector effects: RAC3's pictures are too large, so this mod's own are used");
            m_quads.use(own_pictures());
        }
        if (!m_session.gate.updates || !m_session.gate.hits) {
            m_session.mod.error("infected enemies will weaken but not turn on each other: OpenRAC's calls around the enemies' "
                                "updates are not to be had, perhaps because another mod has them");
        }
        const std::int32_t result = register_weapon(*m_session.framework, mode, assets, *this, m_shooter, m_weapon);
        m_turning.setup(m_weapon, m_balance->bite);
        return result;
    }

    // ---- for the trigger ----

    bool playing() override { return m_session.playing(); }
    void hide_stock_targeting() override { m_session.hero.hold_lancer_targeting(); }
    bool may_fire() override { return m_session.hero.may_fire(); }
    bool aiming() override { return m_session.hero.in_first_person(); }

    bool muzzle(std::size_t level, Muzzle& out) override {
        const Hero& hero = m_session.hero;
        if (!m_session.muzzle(muzzle_of(level), out.from, out.along)) return false;
        out.turned_gun = hero.gun_turns();
        // Along the barrel in the states that turn the gun, and the way his body faces otherwise.
        if (!out.turned_gun && !hero.in_first_person()) out.along = hero.forward();
        out.along = unit(out.along, hero.forward());
        return true;
    }
    Vec place() override { return m_session.hero.position(); }
    Vec aim() override { return m_session.hero.aim(); }

    bool target(Vec from, const Cone& cone, Vec& place) override {
        std::vector<Candidate> all = m_session.world.candidates();
        all.erase(std::remove_if(all.begin(), all.end(), [](const Candidate& c) { return c.breakable; }), all.end());
        all = pick_targets(from, m_session.hero.aim(), cone, all, 1, [&](const Candidate& c) { return m_session.world.sees(from, c); });
        const std::uint32_t at = all.empty() ? 0 : m_session.world.address(all.front().target.slot);
        if (at == 0) return false;
        place = m_session.world.pose(at).place;
        return true;
    }

    void show_landing(Vec from, Vec velocity, float gravity) override {
        m_marked = find_landing(
            from, velocity, gravity, m_session.view.eye,
            [&](Vec a, Vec b, Contact& contact) { return m_session.world.shot(a, b, contact); }, m_mark, m_mark_normal);
    }
    bool spend() override { return m_session.framework->shoot(m_weapon) == ORW_OK; }

    void shoot(std::size_t level, Vec from, Vec along) override {
        m_blobs.shoot(from, along);
        m_spray = {true, level, from, along};
        fired(from);
    }
    void throw_bomb(Vec from, Vec velocity) override {
        m_blobs.throw_bomb(from, velocity);
        m_session.rumble.start(kRumble, kRumbleTicks);
        fired(from);
    }
    void click(Vec from) override { noise(Noise::Empty, from); }
    void hold_firing_pose() override { m_session.hero.hold_firing_pose(); }

    // ---- for the blobs ----

    Swept sweep(const Sweep& sweep) override { return m_bounce.sweep(sweep); }

    std::vector<Near> near(Vec centre, float reach) override {
        struct Found {
            Near near;
            float away;
        };
        std::vector<Found> found;
        for (const Body& b : m_session.world.bodies()) {
            const float away = length(b.centre - centre) - b.radius;
            if ((!b.enemy && !b.breakable) || away > reach) continue;
            Near n;
            n.breakable = b.breakable;
            const std::uint32_t own = m_session.world.address(b.slot);
            if (own == 0 || m_session.world.still(own)) continue;
            n.target = n.breakable ? Target{b.slot, m_session.world.identity(own)} : m_session.enemies.whole(b.slot);
            if (std::any_of(found.begin(), found.end(), [&](const Found& f) { return f.near.target.slot == n.target.slot; })) continue;
            const std::uint32_t at = m_session.world.address(n.target.slot);
            if (at == 0 || !m_session.world.aim(n.target, n.aim)) continue;
            n.place = m_session.world.pose(at).place;
            if (!n.breakable) {
                n.health = health_of(own);
                if (!(n.health > 0.0f)) continue;
                n.immune = m_session.enemies.immune(n.target);
                n.infected = m_infections.find(n.target) != nullptr;
                n.seen = m_session.mod.memory().read<std::uint8_t>(at + 0x31) != 0;
            }
            found.push_back({n, away});
        }
        std::stable_sort(found.begin(), found.end(), [](const Found& a, const Found& b) { return a.away < b.away; });
        std::vector<Near> all;
        for (const Found& f : found) all.push_back(f.near);
        return all;
    }

    void infect(const Near& victim, int ticks) override { m_infections.infect(victim.target, victim.place, ticks); }

    void smash(Vec centre, float reach) override {
        for (const Body& b : m_session.world.bodies()) {
            if (!b.breakable || length(b.centre - centre) > reach + b.radius) continue;
            m_session.post(m_weapon, centre, {b.slot, kSplashHit, 1.0f, unit(b.centre - centre, {0.0f, 0.0f, 1.0f})});
        }
    }

    void noise(Noise noise, Vec at) override {
        m_sounds.play(m_session.mod, static_cast<std::size_t>(clip_of(noise, m_shooter.last())), at, m_session.view.eye);
    }

    // ---- for the infections ----

    bool look(Target enemy, Patient& out) override {
        const std::uint32_t at = m_session.world.address(enemy.slot);
        const auto state = at != 0 ? m_session.mod.memory().read<std::uint8_t>(at + 0x20) : std::uint8_t{0xFF};
        if (state >= 0x80 || m_session.world.identity(at) != enemy.identity || m_session.world.still(at)) return false;
        const std::uint32_t record = m_session.world.target_record(at);
        if (record == 0) return false;
        out.enemy = enemy;
        out.place = m_session.world.pose(at).place;
        out.health = m_session.mod.memory().read<float>(record);
        const auto most = static_cast<float>(m_session.mod.memory().read<std::int16_t>(record + 4));
        out.most_health = std::max(most, out.health);
        return true;
    }

    std::vector<Patient> everyone() override {
        std::vector<Patient> all;
        for (const Candidate& c : m_session.world.enemies()) {
            const Target whole = m_session.enemies.whole(c.target.slot);
            if (std::any_of(all.begin(), all.end(), [&](const Patient& p) { return p.enemy.slot == whole.slot; })) continue;
            Patient p;
            if (look(whole, p) && p.health > 0.0f) all.push_back(p);
        }
        return all;
    }

    void weaken(Target enemy, float health) override {
        const std::uint32_t at = m_session.world.address(enemy.slot), record = at != 0 ? m_session.world.target_record(at) : 0;
        // Never to nothing: only a hit has it die its own death.
        if (record != 0) m_session.mod.memory().write(record, std::max(health, 0.01f));
    }

    void kill(Target enemy) override {
        for (const int slot : m_session.enemies.slots(enemy)) {
            const std::uint32_t at = m_session.world.address(slot);
            if (m_session.world.target_record(at) == 0) continue;
            m_session.post(m_weapon, m_session.world.pose(at).place, {slot, kEndingHit, 1500.0f, {0.0f, 0.0f, 1.0f}});
        }
    }

    // ---- for the mod ----

    void leave_level() override {
        m_turning.clear();
        m_infections.clear();
        m_blobs.clear();
        m_looks.clear();
        m_marked = false, m_spray.any = false;
        m_shapes->forget();
        m_motion.put_away();
        m_glow_prop.restart();
    }
    void enter_level() override {
        m_shapes->restart(m_session.mod);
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
        if (held) m_session.hero.hold_in_both_hands();
        tick_gun(held, level);

        const View& view = m_session.view;
        m_blobs.step(level, *m_balance, view.eye, *this);
        m_infections.step(*m_balance, *this);
        m_turning.prepare();
        show_blobs();
        if (m_quads.ready() && length(view.up) > 0.5f) make_looks(held, level, known ? info.ammo : 0);
        m_quads.seen(m_looks.quads());
        // Marked anew each tick the gun is in hand.
        m_marked = false, m_spray.any = false;
    }

    bool drawing() const override { return !m_looks.quads().empty(); }
    void draw() override { m_quads.draw(m_looks.quads()); }

private:
    static constexpr std::uint32_t kEndingHit = 0x10000;
    static constexpr std::size_t kMostSmoking = 6;  // infected enemies with new smoke in one tick: taking their limbs costs time

    float health_of(std::uint32_t moby) const {
        const std::uint32_t record = m_session.world.target_record(moby);
        return record != 0 ? m_session.mod.memory().read<float>(record) : 0.0f;
    }

    void fired(Vec from) {
        m_session.start_firing_pose();
        m_motion.fired();
        noise(Noise::Shot, from);
    }

    void show_blobs() {
        const openrac::Mod& mod = m_session.mod;
        m_shapes->begin();
        for (const Blob& b : m_blobs.blobs()) {
            const float size = b.size * m_blob.scale;
            m_shapes->show(mod, b.id, b.at, b.x * size, b.y * size, b.z * size, b.kind == Blob::Kind::Ball ? 0.5f : 0.3125f);  // 64 and 40 of 128
        }
        m_shapes->end(mod);
    }

    void make_looks(bool held, std::size_t level, int ammo) {
        const View& view = m_session.view;
        const Looks::Ground ground = [this](Vec from, float down, Vec& at, Vec& normal) {
            Contact below;
            if (!m_session.world.wall(from, from - Vec{0.0f, 0.0f, down}, below)) return false;
            at = below.point, normal = unit(below.normal, {0.0f, 0.0f, 1.0f});
            return true;
        };
        const Hero& hero = m_session.hero;
        m_looks.start({view.eye, view.forward, view.up}, hero.position());
        if (m_spray.any) m_looks.spray(m_spray.level, m_spray.at, m_spray.along, hero.forward(), hero.side(), hero.up(), ground);
        m_looks.shots(m_blobs, ground);
        const std::vector<Infected>& sick = m_infections.all();
        for (std::size_t i = 0; i < std::min(sick.size(), kMostSmoking); ++i) {
            m_looks.infected(m_session.enemies.body(sick[(m_first_smoking + i) % sick.size()].enemy));
        }
        m_first_smoking += kMostSmoking;
        Vec at, along;
        if (held && ammo > 0 && hero.may_fire() && hero.muzzle(muzzle_of(level), at, along)) m_looks.idle(at, level + 1 == kLevels);
        if (m_marked) m_looks.landing(m_mark, m_mark_normal);
        m_looks.finish();
    }

    // The gun's movements and its glow.
    void tick_gun(bool held, std::size_t level) {
        if (!held || level >= m_guns.size() || m_guns[level].model.empty()) {
            m_motion.put_away();
            m_glow_prop.hide(m_session.mod);
            return;
        }
        const Gun& gun = m_guns[level];
        const std::int32_t drawn = m_session.hero.drawn();
        const auto pose = m_motion.tick(gun, m_session.seconds, static_cast<float>(drawn) * m_session.seconds);
        const GunGlow::Colour glow = m_glow.tick(drawn);
        if (m_session.framework->model_animate(m_weapon, pose.clip, pose.seconds, 0) == ORW_OK && !gun.glow.empty()) {
            // Its model is as bright as OpenRAC goes, 255.
            m_glow_prop.show(m_session.mod, gun.glow, gun.scale, {glow[0] / 255.0f, glow[1] / 255.0f, glow[2] / 255.0f}, pose.clip, pose.seconds);
        } else {
            m_glow_prop.hide(m_session.mod);
        }
    }

    struct Spray {
        bool any = false;
        std::size_t level = 0;
        Vec at, along;
    };

    Session& m_session;
    std::uint32_t m_weapon = 0;  // the framework's handle
    const Balance* m_balance = nullptr;
    Shooter m_shooter;
    Blobs m_blobs;
    Infections m_infections;
    Turning m_turning;
    GameBounce m_bounce;
    Looks m_looks;
    GameQuads m_quads;
    Sounds m_sounds;
    Shape m_blob;
    std::unique_ptr<Shapes> m_shapes;
    Spray m_spray;
    bool m_marked = false;
    Vec m_mark, m_mark_normal;
    std::size_t m_first_smoking = 0;
    std::vector<Gun> m_guns;
    GunMotion m_motion;
    GunGlow m_glow;
    HeldProp m_glow_prop;
};

}  // namespace rac3::infector
