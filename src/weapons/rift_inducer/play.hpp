// SPDX-License-Identifier: GPL-3.0-or-later
// The Rift Inducer in the running game. Its shots and black holes are plain balls so far.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "shared/damage.hpp"
#include "shared/props.hpp"
#include "shared/session.hpp"
#include "shared/weapon.hpp"
#include "weapons/rift_inducer/bolt_art.hpp"
#include "weapons/rift_inducer/bolts.hpp"
#include "weapons/rift_inducer/crates.hpp"
#include "weapons/rift_inducer/rift_inducer.hpp"
#include "weapons/rift_inducer/rifts.hpp"

namespace rac3::rift_inducer {

class Play final : public Game, public Victims, public Struck, public Weapon {
public:
    explicit Play(Session& session)
        : m_session(session), m_rifts(session.pal() ? kPal : kNtsc), m_crates(session.mod, session.world),
          m_bolts(session.pal() ? kPal : kNtsc), m_bolt_art(session.mod) {}

    // Registers it with the framework. Returns ORW_OK or ORW_E_*.
    std::int32_t add(BalanceMode mode) {
        m_balance = &balance(mode);
        return register_weapon(*m_session.framework, mode, *this, m_rifts, m_weapon);
    }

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

    void swallow(const Victim& v) override {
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
    }
    void enter_level() override {
        m_balls.restart(m_session.mod);
        m_bolt_art.look();
    }

    void tick() override {
        settle();
        const std::size_t now = level();
        const float damage = m_balance->damage[now - 1];
        m_rifts.tick(m_session.hero.position(), m_session.world, damage, *this,
                     [this](const Rift& r) { m_balls.give_back(m_session.mod, r.look); });
        m_bolts.tick(m_rifts.all(), now == kLevels, damage, m_bolt_art.shape(), *this);
        for (Rift& r : m_rifts.all()) draw(r);
        m_bolt_art.draw(m_bolts.all());
    }

private:
    struct Swallowed {
        Target enemy;
        int ticks;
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

    // The shot is small and solid, and the hole a see-through ball as wide as RAC3's rings.
    void draw(Rift& r) {
        const openrac::Mod& mod = m_session.mod;
        if (r.look < 0) r.look = m_balls.take(mod);
        if (r.look < 0) return;
        const float size = r.flying() ? 0.15f : r.radius;
        if (size <= 0.0f) {
            mod.prop_hide(r.look);
            return;
        }
        const Vec at = r.position;
        const float matrix[16] = {size, 0, 0, 0, 0, size, 0, 0, 0, 0, size, 0, at.x, at.y, at.z, 1};
        const float shot[4] = {1.0f, 0.2f, 0.2f, 1.0f}, hole[4] = {0.5f, 0.2f, 1.0f, 0.5f};
        if (mod.prop_pose(r.look, matrix, r.flying() ? shot : hole, r.flying() ? OPENRAC_PROP_OPAQUE : OPENRAC_PROP_ALPHA)) {
            mod.prop_hide(r.look, false);
        } else {
            r.look = -1;  // the port took it out
        }
    }

    Session& m_session;
    std::uint32_t m_weapon = 0;  // the framework's handle
    const Balance* m_balance = nullptr;
    Rifts m_rifts;
    Crates m_crates;
    std::vector<Swallowed> m_swallowed;
    Bolts m_bolts;
    BoltArt m_bolt_art;
    Props m_balls{"assets/ball.glb"};
};

}  // namespace rac3::rift_inducer
