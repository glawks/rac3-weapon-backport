// SPDX-License-Identifier: GPL-3.0-or-later
// The Disc Blade Gun in the running game: what its discs meet and hurt there, the gun in hand, and how all of
// it looks and sounds.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <list>
#include <memory>
#include <vector>

#include "shared/damage.hpp"
#include "shared/game_quads.hpp"
#include "shared/held_prop.hpp"
#include "shared/markers.hpp"
#include "shared/props.hpp"
#include "shared/session.hpp"
#include "shared/sounds.hpp"
#include "shared/targeting.hpp"
#include "shared/weapon.hpp"
#include "weapons/disc_blade/assets.hpp"
#include "weapons/disc_blade/disc_blade.hpp"
#include "weapons/disc_blade/discs.hpp"
#include "weapons/disc_blade/gun.hpp"
#include "weapons/disc_blade/looks.hpp"

namespace rac3::disc_blade {

class Play final : public Game, public Arena, public Weapon {
public:
    explicit Play(Session& session)
        : m_session(session), m_discs(session.pal() ? kPal : kNtsc), m_quads(session.mod), m_looks(session.particles), m_glow(session.pal()) {}

    // Registers it with the framework, drawn and heard with `assets`. Returns ORW_OK or ORW_E_*.
    std::int32_t add(BalanceMode mode, const Assets& assets) {
        m_balance = &balance(mode);
        m_guns = assets.guns;
        m_model = assets.disc;
        m_props = std::make_unique<Props>(m_model.file);
        for (const Clip& c : assets.noises) m_sounds.add(m_session.mod, {c.file}, c.range);
        if (!m_quads.use(assets.pictures)) {
            m_session.mod.info("Disc Blade Gun effects: RAC3's pictures are too large, so this mod's own are used");
            m_quads.use(own_pictures());
        }
        return register_weapon(*m_session.framework, mode, assets, *this, m_discs, m_weapon);
    }

    // ---- for the trigger ----

    bool playing() override { return m_session.playing(); }
    void hide_stock_targeting() override { m_session.hero.hold_lancer_targeting(); }
    bool may_fire() override { return m_session.hero.may_fire(); }
    bool aiming() override { return m_session.hero.in_first_person(); }

    bool target(const Cone& cone, Candidate& found) override {
        Vec from, along;
        if (!m_session.hero.muzzle({}, from, along)) return false;
        // RAC3 looks for one the way his body faces.
        if (!best(from, m_session.hero.forward(), cone, found)) return false;
        m_marked = {found};
        return true;
    }

    bool target_in_sight(const Cone& cone, Candidate& found) override {
        View now;
        return m_session.camera.view(now) && best(now.eye, now.forward, cone, found);
    }

    bool place(Target target, Vec& at) override {
        const std::uint32_t moby = m_session.world.address(target.slot);
        if (moby == 0 || m_session.world.identity(moby) != target.identity) return false;
        at = m_session.world.pose(moby).place;
        return true;
    }

    bool stance(Vec muzzle, Stance& out) override {
        if (!m_session.muzzle(muzzle, out.from, out.ahead)) return false;
        View now;
        if (!m_session.hero.in_first_person()) {
            out.ahead = m_session.hero.forward();
        } else if (m_session.camera.view(now)) {
            out.ahead = now.forward;
            out.camera_up = now.up;
        }
        out.side = m_session.hero.side();
        return true;
    }

    void fired(Vec muzzle, bool last) override {
        Vec from, along;
        if (!m_session.hero.muzzle(muzzle, from, along)) return;
        m_motion.fired();
        play(last ? Noise::LastShot : Noise::Shot, from);
    }

    void click(bool last) override {
        Vec gun, along;
        if (m_session.hero.muzzle({}, gun, along)) play(last ? Noise::LastEmpty : Noise::Empty, gun);
    }

    void start_firing_pose() override { m_session.start_firing_pose(); }
    void hold_firing_pose() override { m_session.hero.hold_firing_pose(); }

    // ---- for the discs ----

    bool meet(Vec from, Vec to, Target ignored, Meeting& met) override {
        Contact contact;
        if (!m_session.world.shot_past(from, to, ignored, contact)) return false;
        met.point = contact.point, met.normal = contact.normal;
        met.moby = {}, met.kind = Meeting::Kind::Level;
        const std::uint32_t at = contact.moby >= 0 ? m_session.world.address(contact.moby) : 0;
        if (at == 0) return true;
        met.moby = {contact.moby, m_session.world.identity(at)};
        met.kind = m_session.world.is_enemy(at)       ? Meeting::Kind::Enemy
                   : m_session.world.is_breakable(at) ? Meeting::Kind::Breakable
                                                      : Meeting::Kind::Moby;
        return true;
    }

    bool wall(Vec from, Vec to, Vec& normal) override {
        Contact contact;
        if (!m_session.world.wall(from, to, contact)) return false;
        normal = contact.normal;
        return true;
    }

    bool chase(Target target, Vec& aim) override {
        const std::uint32_t at = m_session.world.address(target.slot);
        if (at == 0 || !m_session.world.is_enemy(at) || m_session.world.still(at)) return false;
        const std::uint32_t record = m_session.world.target_record(at);
        return record != 0 && m_session.mod.memory().read<float>(record) > 0.0f && m_session.world.aim(target, aim);
    }

    std::vector<Target> enemies(Vec centre, float reach) override {
        std::vector<Target> all;
        for (const Body& b : m_session.world.bodies()) {
            if (!b.enemy || length(b.centre - centre) > reach + b.radius) continue;
            all.push_back({b.slot, m_session.world.identity(m_session.world.address(b.slot))});
        }
        return all;
    }

    // RAC3 asks its collision for all that is there. By their bounding spheres, only what can be hurt counts
    // here, and what the disc really met.
    bool hurt(Vec at, float reach, float damage, Vec shove, Target met) override {
        bool any = false;
        const Vec way = unit(shove, {0.0f, 0.0f, 1.0f});
        for (const Body& b : m_session.world.bodies()) {
            if (b.slot != met.slot && ((!b.enemy && !b.breakable) || length(b.centre - at) > reach + b.radius)) continue;
            any = true;
            // One that another weapon has taken out of the game cannot be hurt any more.
            if (m_session.world.still(m_session.world.address(b.slot))) continue;
            m_session.post(m_weapon, at, {b.slot, b.breakable ? kCrateHit : kSplashHit, damage, way});
        }
        return any;
    }

    void glance(const Disc& disc, const Meeting& met) override {
        play(met.kind == Meeting::Kind::Enemy ? Noise::Hit : Noise::Bounce, met.point);
        m_looks.glance(disc);
    }

    void burst(const Disc& disc) override {
        play(Noise::Burst, disc.position);
        // What V4's ring of flame runs along: explosion_update asks its collision for all within 1.
        Contact ground;
        if (disc.level == 3) {
            for (const Vec way : {Vec{0.0f, 0.0f, -1.0f}, unit(disc.velocity), Vec{1.0f, 0.0f, 0.0f}, Vec{-1.0f, 0.0f, 0.0f},
                                  Vec{0.0f, 1.0f, 0.0f}, Vec{0.0f, -1.0f, 0.0f}}) {
                if (m_session.world.wall(disc.position, disc.position + way, ground)) break;
            }
        }
        m_looks.burst(disc, ground.point, ground.normal);
    }

    // ---- for the mod ----

    void leave_level() override {
        m_discs.clear();
        m_looks.clear();
        m_shown.clear();
        m_marked.clear();
        hush();
        m_motion.put_away();
        m_glow_prop.restart();
    }
    void enter_level() override {
        m_props->restart(m_session.mod);
        m_markers.restart(m_session.mod);
        m_quads.restart();
    }

    void idle() override {
        float frame[16];
        if (m_session.framework->model_frame(m_weapon, frame) != ORW_OK) m_glow_prop.hide(m_session.mod);
        if (m_session.mod.play_status().phase != OPENRAC_PLAY_MENU) hush();
    }

    void tick() override {
        // Marked anew each tick the gun is in hand.
        m_markers.draw(m_session.mod, m_session.camera, m_marked, m_session.seconds);
        m_marked.clear();
        const View& view = m_session.view;
        m_looks.begin({view.eye, view.forward, view.up});
        orw_weapon_info info{};
        info.size = sizeof info;
        const bool known = m_session.framework->info(m_weapon, &info) == ORW_OK;
        const std::size_t level = std::clamp<std::size_t>(known ? info.level : 1, 1, kLevels) - 1;
        m_discs.tick(m_session.hero.position(), m_session.hero.side(), aiming(), level, m_balance->damage[level], *this);
        // Without a camera nothing can face it.
        if (m_quads.ready() && length(view.up) > 0.5f) m_looks.draw(m_discs.all());
        m_looks.tick_blasts();
        for (const Glint& g : m_looks.glints()) m_session.particles.add(g);
        m_quads.seen(m_looks.quads());
        show_discs();
        tick_hums();
        tick_gun(known && info.in_hand != 0, level);
    }

    bool drawing() const override { return !m_looks.quads().empty(); }
    void draw() override { m_quads.draw(m_looks.quads()); }

private:
    struct Shown {
        std::uint32_t id;
        int prop;
        bool here;
    };
    struct Hum {
        std::uint32_t id;
        std::uint32_t voice;
        bool here;
    };
    static constexpr std::uint32_t kCrateHit = 0x10000;  // RAC3's
    static constexpr std::size_t kMostHums = 6;          // the nearest: a V5 volley would take every voice

    // Never a crate: disc_blade_update calls gun_target with 0 for its last argument, which leaves them out. A
    // disc thrown up at one would not come down on it, as it homes in on enemies only.
    bool best(Vec from, Vec along, const Cone& cone, Candidate& found) const {
        std::vector<Candidate> near = m_session.world.candidates();
        near.erase(std::remove_if(near.begin(), near.end(), [](const Candidate& c) { return c.breakable; }), near.end());
        const std::vector<Candidate> all = pick_targets(from, along, cone, near, 1,
                                                        [&](const Candidate& c) { return m_session.world.sees(from, c); });
        if (all.empty()) return false;
        found = all.front();
        return true;
    }

    void play(Noise noise, Vec from) { m_sounds.play(m_session.mod, static_cast<std::size_t>(noise), from, m_session.view.eye); }

    void show_discs() {
        const openrac::Mod& mod = m_session.mod;
        for (Shown& s : m_shown) s.here = false;
        for (const Disc& d : m_discs.all()) {
            auto known = std::find_if(m_shown.begin(), m_shown.end(), [&](const Shown& s) { return s.id == d.id; });
            if (known == m_shown.end()) known = m_shown.insert(m_shown.end(), Shown{d.id, m_props->take(mod), true});
            known->here = true;
            if (known->prop < 0) continue;
            const float size = d.scale * m_model.size;
            const Vec x = d.forward * size, y = d.side * size, z = d.normal * size, at = d.position;
            const float matrix[16] = {
                x.x,  x.y,  x.z,  0.0f,  //
                y.x,  y.y,  y.z,  0.0f,  //
                z.x,  z.y,  z.z,  0.0f,  //
                at.x, at.y, at.z, 1.0f,
            };
            if (mod.prop_pose(known->prop, matrix)) {
                mod.prop_hide(known->prop, false);
            } else {
                known->prop = -1;  // the port took it out
            }
        }
        for (const Shown& s : m_shown) {
            if (!s.here) m_props->give_back(mod, s.prop);
        }
        m_shown.erase(std::remove_if(m_shown.begin(), m_shown.end(), [](const Shown& s) { return !s.here; }), m_shown.end());
    }

    void tick_hums() {
        const openrac::Mod& mod = m_session.mod;
        const Vec ear = m_session.view.eye;
        std::vector<const Disc*> near;
        for (const Disc& d : m_discs.all()) near.push_back(&d);
        const std::size_t count = std::min(near.size(), kMostHums);
        std::partial_sort(near.begin(), near.begin() + static_cast<std::ptrdiff_t>(count), near.end(),
                          [&](const Disc* a, const Disc* b) { return length(a->position - ear) < length(b->position - ear); });
        for (Hum& h : m_hums) h.here = false;
        for (std::size_t i = 0; i < count; ++i) {
            auto known = std::find_if(m_hums.begin(), m_hums.end(), [&](const Hum& h) { return h.id == near[i]->id; });
            if (known == m_hums.end()) known = m_hums.insert(m_hums.end(), Hum{near[i]->id, 0, true});
            known->here = true;
            m_sounds.hold(mod, static_cast<std::size_t>(Noise::Hum), near[i]->position, ear, known->voice);
        }
        for (Hum& h : m_hums) {
            if (!h.here) Sounds::stop(mod, h.voice);
        }
        m_hums.remove_if([](const Hum& h) { return !h.here; });
    }

    void hush() {
        for (Hum& h : m_hums) Sounds::stop(m_session.mod, h.voice);
        m_hums.clear();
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
    Discs m_discs;
    GameQuads m_quads;
    Looks m_looks;
    Sounds m_sounds;
    std::vector<Candidate> m_marked;
    Markers m_markers{"assets/marker.glb"};
    DiscModel m_model;
    std::unique_ptr<Props> m_props;
    std::vector<Shown> m_shown;
    std::list<Hum> m_hums;
    std::vector<Gun> m_guns;
    GunMotion m_motion;
    GunGlow m_glow;
    HeldProp m_glow_prop;
};

}  // namespace rac3::disc_blade
