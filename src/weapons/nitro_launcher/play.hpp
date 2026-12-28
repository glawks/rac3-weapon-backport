// SPDX-License-Identifier: GPL-3.0-or-later
// The Nitro Launcher in the running game: what its charges meet and hurt there, the gun in hand, and how all of it
// looks and sounds.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "shared/game_quads.hpp"
#include "shared/held_prop.hpp"
#include "shared/session.hpp"
#include "shared/sounds.hpp"
#include "shared/targeting.hpp"
#include "shared/weapon.hpp"
#include "weapons/nitro_launcher/assets.hpp"
#include "weapons/nitro_launcher/charges.hpp"
#include "weapons/nitro_launcher/effects.hpp"
#include "weapons/nitro_launcher/gun.hpp"
#include "weapons/nitro_launcher/looks.hpp"
#include "weapons/nitro_launcher/nitro_launcher.hpp"
#include "weapons/nitro_launcher/pictures.hpp"
#include "weapons/nitro_launcher/shapes.hpp"

namespace rac3::nitro_launcher {

class Play final : public Game, public Field, public Weapon {
public:
    explicit Play(Session& session)
        : m_session(session), m_steps(session.seconds * 60.0f), m_effects(session.particles), m_quads(session.mod), m_glow(session.pal()) {}

    // Registers it with the framework, drawn and heard with `assets`. Returns ORW_OK or ORW_E_*.
    std::int32_t add(BalanceMode mode, const Assets& assets) {
        m_guns = assets.guns;
        m_charge = assets.charge;
        m_shapes = std::make_unique<Shapes>(m_charge.mesh);
        for (const Clip& c : assets.noises) m_sounds.add(m_session.mod, {c.file}, c.range);
        if (!m_quads.use(m_looks.use(assets.pictures))) {
            m_session.mod.info("Nitro Launcher effects: RAC3's pictures are too large, so this mod's own are used");
            m_quads.use(m_looks.use(own_pictures()));
        }
        return register_weapon(*m_session.framework, mode, assets, *this, m_charges, m_weapon);
    }

    // ---- for the trigger ----

    bool playing() override { return m_session.playing(); }
    void hide_stock_targeting() override { m_session.hero.hold_lancer_targeting(); }
    bool may_fire() override { return m_session.hero.may_fire() && m_session.hero.drawn() >= (m_session.pal() ? 19 : 23); }
    bool aiming() override { return m_session.hero.in_first_person(); }
    bool muzzle(Vec offset, Vec& from) override {
        Vec along;
        return m_session.muzzle(offset, from, along);
    }
    Vec place() override { return m_session.hero.position(); }
    Vec aim() override { return m_session.hero.aim(); }
    Vec side() override { return m_session.hero.side(); }

    bool target(Vec from, Vec& place) override {
        const std::vector<Candidate> all = m_session.world.candidates();
        const Candidate* const best =
            pick_target(from, m_session.hero.aim(), all, [&](const Candidate& c) { return m_session.world.sees(from, c); });
        const std::uint32_t at = best != nullptr ? m_session.world.address(best->target.slot) : 0;
        if (at == 0) return false;
        place = m_session.world.pose(at).place;
        return true;
    }

    void show_landing(Vec from, Vec velocity, float gravity) override {
        m_marked = find_landing(
            from, velocity, gravity, m_session.view.eye,
            [&](Vec a, Vec b, Contact& contact) { return m_session.world.shot(a, b, contact); }, m_mark, m_mark_normal);
    }

    void fired(std::size_t level) override {
        Vec from, along;
        if (!m_session.hero.muzzle(muzzle_of(level), from, along)) return;
        const bool last = level + 1 == kLevels;
        m_motion.fired();
        play(last ? Noise::LastShot : Noise::Shot, from);
        m_session.rumble.start(kRumble, rumble_ticks(m_session.pal(), last));
    }

    void click(bool last) override {
        Vec gun, along;
        if (m_session.hero.muzzle({}, gun, along)) play(last ? Noise::LastEmpty : Noise::Empty, gun);
    }

    void start_firing_pose() override { m_session.start_firing_pose(); }
    void hold_firing_pose() override { m_session.hero.hold_firing_pose(); }

    // ---- for the charges ----

    bool shot(Vec from, Vec to, Contact& contact) override { return m_session.world.shot(from, to, contact); }
    bool ground(Vec from, Vec to, Vec& point) override { return m_session.world.ground(from, to, point); }
    bool find(Target target, Vec& place, Vec& aim) override { return m_session.world.find(target, place, aim); }
    bool breakable(int slot) override {
        const std::uint32_t at = m_session.world.address(slot);
        return at != 0 && m_session.world.is_breakable(at);
    }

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
            found.push_back({n, away - b.radius});
        }
        std::stable_sort(found.begin(), found.end(), [](const Found& a, const Found& b) { return a.away < b.away; });
        std::vector<Near> all;
        for (const Found& f : found) all.push_back(f.near);
        return all;
    }

    void hit(int slot, std::uint32_t mask, float damage, Vec from, Vec push) override {
        m_session.post(m_weapon, from, {slot, mask, damage, unit(push, {0.0f, 0.0f, 1.0f})});
    }

    void went_off(const Blast& blast) override { play(Noise::Blast, blast.at); }
    void flashed(const Blast& blast) override { m_effects.flashed(blast); }
    void burst(const Blast& blast) override {
        m_effects.burst(blast, m_session.view.eye);
        m_looks.burst(blast, m_session.view.eye);
        if (blast.last()) m_session.rumble.start(kBlastRumble, blast_rumble_ticks(m_session.pal()));
    }
    void burned(const Blast& blast) override {
        m_effects.burned(blast);
        m_looks.burned(blast);
    }
    void struck(const Cloud& cloud, Vec to) override { m_looks.struck(cloud, to); }
    void flew(const Fragment& fragment) override { m_effects.flew(fragment); }
    void burst(const Fragment& fragment) override { m_effects.burst(fragment, m_session.view.eye); }

    // ---- for the mod ----

    void leave_level() override {
        m_charges.clear();
        m_effects.clear();
        m_looks.clear();
        m_marked = false;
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
        tick_gun();
        for (int steps = m_steps.next(); steps > 0; --steps) {
            m_charges.step(m_session.hero.position(), *this);
            m_looks.step();
        }
        m_effects.tick(m_session.view.eye);
        show_charges();
        if (m_quads.ready()) make_looks();
        // Marked anew each tick the gun is in hand.
        m_marked = false;
    }

    bool drawing() const override { return !m_looks.quads().empty(); }
    void draw() override { m_quads.draw(m_looks.quads()); }

    // Over the level, each frame.
    void draw_over(const openrac_overlay& overlay) const override {
        const float flash = m_effects.flash();
        if (flash <= 0.0f || !openrac::overlay_set_blend(&overlay, OPENRAC_OVERLAY_BLEND_ADD)) return;
        overlay.rect(overlay.context, 0.0f, 0.0f, 512.0f, 448.0f,
                     0xFFFFFF00u | static_cast<std::uint32_t>(std::lround(std::min(flash, 1.0f) * 255.0f)));
    }

private:
    void play(Noise noise, Vec from) { m_sounds.play(m_session.mod, static_cast<std::size_t>(noise), from, m_session.view.eye); }

    void show_charges() {
        const openrac::Mod& mod = m_session.mod;
        m_shapes->begin();
        for (const Charge& c : m_charges.charges()) {
            const float size = m_charge.scale;
            m_shapes->show(mod, c.id, c.at + c.velocity * m_steps.ahead(), c.x * size, c.y * size, c.z * size);
        }
        m_shapes->end(mod);
    }

    static constexpr float kShadowReach = 40.0f;  // units: what is further below a charge has no shadow of it

    void make_looks() {
        const View& view = m_session.view;
        Eye eye;
        eye.at = view.eye, eye.forward = view.forward, eye.up = view.up;
        eye.level_up = m_session.hero.up();
        eye.hero = m_session.hero.position(), eye.hero_forward = m_session.hero.forward();
        m_looks.begin(eye, [this](Vec at) { return m_quads.on_screen(at); });
        for (const Charge& c : m_charges.charges()) {
            const Vec at = c.at + c.velocity * m_steps.ahead();
            Contact below;
            if (m_session.world.wall(at + eye.level_up * 0.5f, at - eye.level_up * kShadowReach, below)) m_looks.shadow(at, below.point, below.normal);
        }
        m_looks.draw(m_charges, m_steps.ahead());
        if (m_marked) m_looks.landing(m_mark, m_mark_normal);
        m_quads.seen(m_looks.quads());
    }

    // The gun's movements and its glow.
    void tick_gun() {
        orw_weapon_info info{};
        info.size = sizeof info;
        if (m_session.framework->info(m_weapon, &info) != ORW_OK || !info.in_hand || info.level < 1 || info.level > m_guns.size()) {
            m_motion.put_away();
            m_glow_prop.hide(m_session.mod);
            return;
        }
        const Gun& gun = m_guns[info.level - 1];
        const std::int32_t drawn = m_session.hero.drawn();
        const auto pose = m_motion.tick(gun, m_session.seconds, static_cast<float>(drawn) * m_session.seconds);
        const float glow = m_glow.tick(drawn);
        if (!gun.model.empty() && m_session.framework->model_animate(m_weapon, pose.clip, pose.seconds, 0) == ORW_OK && !gun.glow.empty()) {
            // Its model is as bright as OpenRAC goes, 255.
            m_glow_prop.show(m_session.mod, gun.glow, gun.scale, glow / 255.0f, pose.clip, pose.seconds);
        } else {
            m_glow_prop.hide(m_session.mod);
        }
    }

    Session& m_session;
    std::uint32_t m_weapon = 0;  // the framework's handle
    Charges m_charges;
    Steps m_steps;
    Effects m_effects;
    Looks m_looks;
    GameQuads m_quads;
    Sounds m_sounds;
    Shape m_charge;
    std::unique_ptr<Shapes> m_shapes;
    bool m_marked = false;
    Vec m_mark, m_mark_normal;
    std::vector<Gun> m_guns;
    GunMotion m_motion;
    GunGlow m_glow;
    HeldProp m_glow_prop;
};

}  // namespace rac3::nitro_launcher
