// SPDX-License-Identifier: GPL-3.0-or-later
// The Suck Cannon in the running game: what it may take there, what it shoots, the gun in hand, and how all of it looks
// and sounds.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "shared/blast.hpp"
#include "shared/game_bounce.hpp"
#include "shared/game_crates.hpp"
#include "shared/game_quads.hpp"
#include "shared/held_prop.hpp"
#include "shared/markers.hpp"
#include "shared/session.hpp"
#include "shared/shapes.hpp"
#include "shared/sounds.hpp"
#include "shared/weapon.hpp"
#include "weapons/suck_cannon/assets.hpp"
#include "weapons/suck_cannon/gun.hpp"
#include "weapons/suck_cannon/looks.hpp"
#include "weapons/suck_cannon/reel.hpp"
#include "weapons/suck_cannon/shots.hpp"
#include "weapons/suck_cannon/suck_cannon.hpp"
#include "weapons/suck_cannon/vortex.hpp"

namespace rac3::suck_cannon {

class Play final : public Game, public Catcher, public Field, public Weapon {
public:
    explicit Play(Session& session)
        : m_session(session), m_pace{session.pal()}, m_handler(session.pal()), m_vortex(m_pace), m_reel(m_pace), m_shots(m_pace),
          m_crates(session.mod, session.world), m_bounce(session.mod, session.hero), m_looks(m_pace), m_blasts(session.particles),
          m_quads(session.mod), m_glow(m_pace),
          // moby_spawn_bolt_pickups.
          m_spill(find_function<Spill>(session.mod, "func_002ADB78", "func_002AE9E0", "002AE6D8")) {}

    // Registers it with the framework, drawn and heard with `assets`. Returns ORW_OK or ORW_E_*.
    std::int32_t add(BalanceMode mode, const Assets& assets) {
        m_balance = &balance(mode);
        m_guns = assets.guns;
        m_crate = assets.crate;
        m_shapes = std::make_unique<Shapes>(m_crate.mesh);
        for (const Sound& s : assets.sounds) m_sounds.add(m_session.mod, {s.file}, s.range);
        if (!m_quads.use(assets.pictures)) {
            m_session.mod.info("Suck Cannon effects: RAC3's pictures are too large, so this mod's own are used");
            m_quads.use(own_pictures());
        }
        return register_weapon(*m_session.framework, mode, assets, *this, m_handler, m_weapon);
    }

    // ---- for the trigger ----

    bool playing() override { return m_session.playing(); }
    void hide_stock_targeting() override { m_session.hero.hold_lancer_targeting(); }
    bool may_fire() override { return m_session.hero.may_fire(); }
    std::size_t held() override { return m_reel.held().size(); }
    bool reeling() override { return m_reel.reeling(); }

    void suck(bool first, bool draws_bolts, bool grabs) override {
        Vec from, along;
        const std::size_t now = level();
        if (!m_session.muzzle(muzzle_of(now), from, along)) return;
        if (first) m_session.start_firing_pose();
        m_session.hero.hold_firing_pose();
        const Vec side = unit(cross(m_session.hero.up(), along), m_session.hero.side());
        m_vortex.suck(from, along, cross(along, side), now, [this](Vec a, Vec b, Vec& at) {
            Contact met;
            if (!m_session.world.wall(a, b, met)) return false;
            at = met.point;
            return true;
        });
        m_sucking = true;
        if (grabs) m_reel.grab(m_vortex, static_cast<std::size_t>(m_balance->capacity[now]), *this);
        if (draws_bolts) draw_bolts();
    }

    void aim() override {
        m_target = {};
        m_marked.clear();
        m_session.hero.hold_firing_pose();
        Vec from, along;
        if (!m_session.muzzle(muzzle_of(level()), from, along)) return;
        const bool looks = free_aim();
        const std::vector<Candidate> all = pick_targets(from, looks ? along : m_session.hero.forward(), looks ? kSight : kCone, m_session.world.candidates(), 1,
                                                        [&](const Candidate& c) { return m_session.world.sees(from, c); });
        if (all.empty()) return;
        m_target = all.front().target;
        if (!looks) m_marked = all;
    }

    bool shoot() override {
        const std::size_t now = level();
        Vec from, along, aim;
        if (!m_session.muzzle(muzzle_of(now), from, along) || m_reel.held().empty()) return false;
        if (m_session.framework->shoot(m_weapon) != ORW_OK) return false;
        int thing = kCrate;
        m_reel.take_out(thing);
        const Hero& hero = m_session.hero;
        if (!free_aim()) along = m_target && m_session.world.aim(m_target, aim) ? unit(aim - from, hero.forward()) : hero.forward();
        m_session.start_firing_pose();
        m_shots.shoot(thing, now, from, along, hero.forward(), hero.up(), m_target);
        noise(now + 1 == kLevels ? Clip::LastShot : Clip::Shot, from);
        m_mouth = true;
        return true;
    }

    // ---- for the reel ----

    std::vector<Prey> prey() override {
        std::vector<Prey> all;
        for (const Body& b : m_session.world.bodies()) {
            if (!b.enemy && !b.breakable) continue;
            const std::uint32_t at = m_session.world.address(b.slot);
            if (at == 0 || m_session.world.still(at)) continue;
            Prey p;
            p.target = {b.slot, m_session.world.identity(at)};
            p.crate = b.breakable;
            p.thing = m_session.mod.memory().read<std::int16_t>(at + 0xAA);
            p.centre = b.centre, p.radius = b.radius;
            if (b.breakable ? m_crates.may_take(p.target) && m_crates.movable(p.target) : small(b, at, p.target)) all.push_back(p);
        }
        return all;
    }

    bool take(const Prey& p, std::vector<Pose>& parts) override {
        const std::uint32_t at = m_session.world.address(p.target.slot);
        if (p.crate) {
            parts = {m_session.world.pose(at)};
            return true;
        }
        const std::uint32_t record = m_session.world.target_record(at);
        if (record == 0) return false;
        const float health = m_session.mod.memory().read<float>(record);
        // The framework notes whose kill it will be from the hit. Held still, the enemy never reads it.
        if (!m_session.post(m_weapon, p.centre, {p.target.slot, kSplashHit, health + 1.0f, {0.0f, 0.0f, 1.0f}}) || !m_session.enemies.seize(p.target)) return false;
        parts = m_session.enemies.poses(p.target);
        return true;
    }

    bool put(const Prey& p, const std::vector<Pose>& parts) override {
        return p.crate ? m_crates.put(p.target, parts.front()) : m_session.enemies.put(p.target, parts);
    }

    void swallow(const Prey& p) override {
        if (p.crate) {
            m_crates.swallow(p.target);
        } else {
            m_session.enemies.tint(p.target, 0, 0.0f);  // out of sight
            m_session.enemies.finish(p.target);
            m_swallowed.push_back({p.target, kSettleTicks});
        }
        m_session.framework->add_ammo(m_weapon, 1, nullptr);
        noise(level() + 1 == kLevels ? Clip::LastSwallow : Clip::Swallow, m_muzzle);
        m_mouth = true;
    }

    // ---- for the shots ----

    bool meets(Vec from, Vec to, float radius, Contact& contact) override {
        if (m_session.world.shot(from, to, contact)) return true;
        const Swept ball = m_bounce.sweep({from, to, to - from, radius, 1.0f, 0});
        if (!ball.hit) return false;
        contact = {ball.at, ball.moby, ball.normal};
        return true;
    }

    bool follow(Target target, Vec& at) override {
        const std::uint32_t moby = m_session.world.address(target.slot);
        if (moby == 0 || m_session.world.still(moby)) return false;
        const std::uint32_t record = m_session.world.target_record(moby);
        return record != 0 && m_session.mod.memory().read<float>(record) > 0.0f && m_session.world.aim(target, at);
    }

    void hurt(Vec centre, float reach, int direct, float damage, Vec way) override {
        const auto hit = [&](int slot, std::uint32_t kind) {
            // One that a weapon has taken out of the game cannot be hurt any more.
            const std::uint32_t at = m_session.world.address(slot);
            if (at != 0 && !m_session.world.still(at)) m_session.post(m_weapon, centre, {slot, kind, damage, way});
        };
        if (direct >= 0) hit(direct, kDirectHit);
        for (const Body& b : m_session.world.bodies()) {
            if (b.slot != direct && length(b.centre - centre) <= reach + b.radius) hit(b.slot, kSplashHit);
        }
    }

    // ---- for the mod ----

    void leave_level() override {
        // Every moby went with the level, those it threw too.
        m_thrown.clear();
        m_shots.clear();
        m_vortex.clear();
        m_reel.empty();
        m_crates.clear();
        m_swallowed.clear();
        m_looks.clear();
        m_blasts.clear();
        m_marked.clear();
        m_target = {};
        m_sucking = m_mouth = false;
        m_empties = true;
        m_handler.put_away();
        m_motion.put_away();
        m_shapes->forget();
        m_glow_prop.restart();
        Sounds::stop(m_session.mod, m_loop);
    }
    void enter_level() override {
        m_shapes->restart(m_session.mod);
        m_markers.restart(m_session.mod);
        m_quads.restart();
    }

    void idle() override {
        Sounds::stop(m_session.mod, m_loop);
        m_sucking = false;
        m_marked.clear();
        float frame[16];
        if (m_session.framework->model_frame(m_weapon, frame) != ORW_OK) m_glow_prop.hide(m_session.mod);
    }

    void tick() override {
        settle();
        orw_weapon_info info{};
        info.size = sizeof info;
        const bool known = m_session.framework->info(m_weapon, &info) == ORW_OK, held = known && info.in_hand != 0;
        const std::size_t now = std::clamp<std::size_t>(known ? info.level : 1, 1, kLevels) - 1;
        if (known) count(info.ammo);
        Vec along;
        if (held) {
            m_session.hero.hold_in_both_hands();
        } else {
            m_handler.put_away();
        }
        if (!held || !m_session.muzzle(muzzle_of(now), m_muzzle, along)) m_muzzle = m_session.hero.ahead(0.0f, 0.0f);
        tick_gun(held, now);
        if (!m_sucking) m_vortex.release();
        m_reel.tick(m_muzzle, *this);
        m_shots.step(m_balance->damage[now], *this);
        spill();
        show_thrown();
        sound(now);

        const View& view = m_session.view;
        m_markers.draw(m_session.mod, m_session.camera, m_marked, m_session.seconds);
        // Without a camera nothing can face it.
        if (m_quads.ready() && length(view.up) > 0.5f) {
            m_looks.start({view.eye, view.forward, view.up});
            m_looks.vortex(m_vortex, now);
            if (m_mouth && held) m_looks.mouth(m_muzzle);
            m_looks.shots(m_shots, m_blasts, m_session.particles);
            m_looks.finish();
        }
        m_blasts.tick(view.eye);
        m_quads.seen(m_looks.quads());
        // Said anew each tick the gun is in hand.
        m_sucking = m_mouth = false;
        m_marked.clear();
    }

    bool drawing() const override { return !m_looks.quads().empty(); }
    void draw() override { m_quads.draw(m_looks.quads()); }

private:
    using Spill = void (*)(int moby, int low, int high, int flags, int surface, int most, float height);
    struct Swallowed {
        Target enemy;
        int ticks;
    };
    // The moby a shot is shown by.
    struct Thrown {
        std::uint32_t shot;
        int slot;  // -1: this mod's own crate
        std::uint32_t identity;
        float scale;  // its class's own
        bool here = true;
    };
    static constexpr int kSettleTicks = 3;
    static constexpr std::uint32_t kScale = 0x2C, kCollision = 0x98;  // in a moby

    void noise(Clip clip, Vec at) { m_sounds.play(m_session.mod, static_cast<std::size_t>(clip), at, m_session.view.eye); }

    std::size_t level() const {
        orw_weapon_info info{};
        info.size = sizeof info;
        const bool known = m_session.framework->info(m_weapon, &info) == ORW_OK;
        return std::clamp<std::size_t>(known ? info.level : 1, 1, kLevels) - 1;
    }

    // In first person, and in the states that turn the gun, where shots go along it.
    bool free_aim() const { return m_session.hero.in_first_person() || m_session.hero.gun_turns(); }

    // RAC3 marks each kind it may take. RAC2's have no such mark, so this goes by their health and size.
    bool small(const Body& b, std::uint32_t at, Target target) {
        const std::uint32_t record = m_session.world.target_record(at);
        if (record == 0) return false;
        const openrac::Memory memory = m_session.mod.memory();
        // Its full health is at +4 (moby_scale_by_difficulty, func_L00_002E3BA0).
        const float health = memory.read<float>(record), full = std::max<float>(memory.read<std::int16_t>(record + 4), health);
        const Target whole = m_session.enemies.doomed(b.slot, health);
        const bool may = whole && whole.slot == target.slot && full <= m_balance->small_health && b.radius <= m_balance->small_radius &&
                         m_session.enemies.slots(target).size() == 1;
        const int kind = memory.read<std::int16_t>(at + 0xAA), where = m_session.mod.play_status().level;
        // To set the two limits by: once for each class and level of the game.
        if (health > 0.0f && m_noted.insert({where, kind}).second) {
            m_session.mod.info("Suck Cannon: level " + std::to_string(where) + ", enemy class " + std::to_string(kind) + " has " +
                               std::to_string(static_cast<int>(full)) + " health and a radius of " + std::to_string(b.radius) +
                               (may ? ": small enough to take" : ": too large to take"));
        }
        return may;
    }

    // What is inside is the ammo, and the other way round. RAC3 keeps what is inside in the level's own memory, so it is
    // gone with the level. Rounds that came from elsewhere are crates.
    void count(int ammo) {
        if (m_empties) {
            m_empties = false;
            if (ammo > 0) m_session.framework->add_ammo(m_weapon, -ammo, nullptr);
            m_reel.empty();
            return;
        }
        const auto rounds = static_cast<std::size_t>(std::clamp(ammo, 0, 99));
        while (m_reel.held().size() < rounds) m_reel.put_in(kCrate);
        while (m_reel.held().size() > rounds) m_reel.lose_last();
    }

    // suck_cannon_collect_bolt_coins: the bolts that lie in the vortex come to him.
    void draw_bolts() {
        struct Ball {
            std::size_t ring;
            float radius;
        };
        constexpr Ball kBalls[] = {{9, 2.5f}, {6, 1.7f}, {4, 1.4f}, {2, 1.2f}};
        const openrac::Memory memory = m_session.mod.memory();
        for (const openrac_moby& m : m_session.mod.moby_list()) {
            if (m.oclass < 13 || m.oclass > 19 || m.state != 3 || m.slot < 0) continue;
            const Vec at = {m.position[0], m.position[1], m.position[2]};
            if (std::none_of(std::begin(kBalls), std::end(kBalls), [&](const Ball& b) { return length(at - m_vortex.centres()[b.ring]) < b.radius; })) continue;
            const std::uint32_t moby = m_session.world.address(m.slot);
            const auto own = moby != 0 ? memory.read<std::uint32_t>(moby + 0x68) : 0;
            // `activated` of UpdateBoltPickupMoby: it flies to him from then on.
            if (GameWorld::in_memory(own)) memory.write(own + 0x42, std::uint8_t{1});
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

    std::uint32_t address(const Thrown& t) const {
        const std::uint32_t at = t.slot >= 0 ? m_session.world.address(t.slot) : 0;
        return at != 0 && m_session.world.identity(at) == t.identity ? at : 0;
    }

    // A crate that breaks leaves up to two bolts.
    void spill() {
        for (const ShotEvent& e : m_shots.events()) {
            if (e.kind != ShotEvent::Kind::Ends || e.comet || !falls_apart(e.thing)) continue;
            noise(Clip::Crate, e.at);
            const int bolts = m_random.whole(0, 2);
            if (bolts == 0 || m_spill == nullptr) continue;
            for (const Thrown& t : m_thrown) {
                // 0x20: as many as it says, whatever the level has given so far.
                if (const std::uint32_t at = t.shot == e.id ? address(t) : 0) m_spill(static_cast<int>(at), bolts, bolts, 3 | 0x20, -1, 0, 0.0f);
            }
        }
    }

    // What flies is a moby of its class, which the mod moves. Where the level has none of that class, it is a crate of ours.
    void show_thrown() {
        const openrac::Mod& mod = m_session.mod;
        for (Thrown& t : m_thrown) t.here = false;
        m_shapes->begin();
        for (const Shot& s : m_shots.all()) {
            if (s.comet) continue;
            auto known = std::find_if(m_thrown.begin(), m_thrown.end(), [&](const Thrown& t) { return t.shot == s.id; });
            if (known == m_thrown.end()) known = m_thrown.insert(m_thrown.end(), made(s));
            known->here = true;
            const Pose pose = {s.at, {std::atan2(s.y.z, s.z.z), -std::asin(std::clamp(s.x.z, -1.0f, 1.0f)), std::atan2(s.x.y, s.x.x)}, known->scale * s.size};
            if (const std::uint32_t at = address(*known)) {
                m_session.world.put(at, pose);
            } else {
                const float size = s.size * m_crate.scale;
                m_shapes->show(mod, s.id, s.at, s.x * size, s.y * size, s.z * size);
            }
        }
        m_shapes->end(mod);
        for (const Thrown& t : m_thrown) {
            if (!t.here && address(t) != 0) mod.moby_kill(t.slot);
        }
        m_thrown.erase(std::remove_if(m_thrown.begin(), m_thrown.end(), [](const Thrown& t) { return !t.here; }), m_thrown.end());
    }

    Thrown made(const Shot& s) const {
        Thrown t{s.id, -1, 0, 1.0f};
        openrac_moby pose{};
        pose.size = sizeof pose;
        pose.position[0] = s.at.x, pose.position[1] = s.at.y, pose.position[2] = s.at.z;
        pose.anim_speed = 1.0f;
        const int slot = m_session.mod.moby_spawn(s.thing, pose);
        const std::uint32_t at = slot >= 0 ? m_session.world.address(slot) : 0;
        if (at == 0) return t;
        const openrac::Memory memory = m_session.mod.memory();
        memory.write(at + kCollision, std::uint32_t{0});  // nothing meets it, this weapon's shots least of all
        t.slot = slot, t.identity = m_session.world.identity(at), t.scale = memory.read<float>(at + kScale);
        return t;
    }

    void sound(std::size_t now) {
        const Clip clip = now + 1 == kLevels ? Clip::LastSuck : Clip::Suck;
        if (!m_sucking || clip != m_loop_clip) Sounds::stop(m_session.mod, m_loop);
        m_loop_clip = clip;
        if (m_sucking) m_sounds.hold(m_session.mod, static_cast<std::size_t>(clip), m_muzzle, m_session.view.eye, m_loop);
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
        const auto pose = m_motion.tick(gun, m_session.seconds, static_cast<float>(drawn) * m_session.seconds, m_sucking);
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
    Handler m_handler;
    Vortex m_vortex;
    Reel m_reel;
    Shots m_shots;
    Crates m_crates;
    GameBounce m_bounce;
    Looks m_looks;
    Blasts m_blasts;
    GameQuads m_quads;
    Sounds m_sounds;
    Markers m_markers{"assets/marker.glb"};
    Shape m_crate;
    std::unique_ptr<Shapes> m_shapes;
    std::vector<Gun> m_guns;
    GunMotion m_motion;
    GunGlow m_glow;
    HeldProp m_glow_prop;
    Random m_random{23};
    Spill m_spill = nullptr;
    std::set<std::pair<int, int>> m_noted;  // level of the game, class
    std::vector<Swallowed> m_swallowed;
    std::vector<Thrown> m_thrown;
    std::vector<Candidate> m_marked;
    Target m_target;
    Vec m_muzzle;
    bool m_sucking = false, m_mouth = false;  // in this tick
    bool m_empties = true;                    // a level has begun
    std::uint32_t m_loop = 0;                 // a voice
    Clip m_loop_clip = Clip::Suck;
};

}  // namespace rac3::suck_cannon
