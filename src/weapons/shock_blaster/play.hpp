// SPDX-License-Identifier: GPL-3.0-or-later
// The Shock Blaster in the running game: what its shots meet and hurt there, the gun in hand, and how all of it looks
// and sounds.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "shared/game_quads.hpp"
#include "shared/held_prop.hpp"
#include "shared/session.hpp"
#include "shared/sounds.hpp"
#include "shared/weapon.hpp"
#include "weapons/shock_blaster/assets.hpp"
#include "weapons/shock_blaster/blaster.hpp"
#include "weapons/shock_blaster/gun.hpp"
#include "weapons/shock_blaster/looks.hpp"
#include "weapons/shock_blaster/shock_blaster.hpp"

namespace rac3::shock_blaster {

class Play final : public Game, public Field, public Weapon {
public:
    explicit Play(Session& session)
        : m_session(session), m_blaster(session.pal()), m_looks(session.pal()), m_quads(session.mod), m_glow(session.pal()) {}

    // Registers it with the framework, drawn and heard with `assets`. Returns ORW_OK or ORW_E_*.
    std::int32_t add(BalanceMode mode, const Assets& assets) {
        m_guns = assets.guns;
        for (const Clip& c : assets.noises) m_sounds.add(m_session.mod, {c.file}, c.range);
        if (!m_quads.use(assets.pictures)) {
            m_session.mod.info("Shock Blaster effects: RAC3's pictures are too large, so this mod's own are used");
            m_quads.use(own_pictures());
        }
        return register_weapon(*m_session.framework, mode, assets, *this, m_blaster, m_weapon);
    }

    // ---- for the trigger ----

    bool playing() override { return m_session.playing(); }
    void hide_stock_targeting() override { m_session.hero.hold_lancer_targeting(); }
    bool may_fire() override { return m_session.hero.may_fire(); }
    bool raised() override { return m_session.hero.in_firing_pose() || m_session.hero.gun_turns(); }

    bool stance(std::size_t level, Stance& out) override {
        Vec along, x, y, z;
        const Hero& hero = m_session.hero;
        if (!m_session.muzzle(muzzle_of(level), out.muzzle, along) || !hero.muzzle({}, out.gun, x)) return false;
        out.aim = unit(along, hero.forward());
        hero.muzzle(tip_of(level), out.tip, along);
        hero.muzzle({1.0f, 0.0f, 0.0f}, x, along), hero.muzzle({0.0f, 1.0f, 0.0f}, y, along), hero.muzzle({0.0f, 0.0f, 1.0f}, z, along);
        out.x = unit(x - out.gun), out.y = unit(y - out.gun), out.z = unit(z - out.gun);
        out.up = hero.up(), out.ahead = hero.forward(), out.hero = hero.position(), out.moves = hero.moves();
        View now;
        const bool seen = m_session.camera.view(now);
        out.eye = seen ? now.eye : out.hero;
        out.first_person = hero.in_first_person();
        // His gun is not seen then.
        if (out.first_person) out.tip = out.muzzle;
        return true;
    }

    Field& field() override { return *this; }
    void start_firing_pose() override { m_session.start_firing_pose(); }
    void hold_firing_pose() override { m_session.hero.hold_firing_pose(); }
    void shake() override { m_session.rumble.start(kRumble, rumble_ticks(m_session.pal())); }

    // ---- for the blaster ----

    bool shot(Vec from, Vec to, Contact& contact) override { return m_session.world.shot(from, to, contact); }
    std::vector<Body> bodies() override { return m_session.world.bodies(); }
    std::uint32_t identity(int slot) override {
        const std::uint32_t at = m_session.world.address(slot);
        return at != 0 ? m_session.world.identity(at) : 0;
    }
    std::vector<Candidate> enemies() override {
        std::vector<Candidate> all = m_session.world.candidates();
        all.erase(std::remove_if(all.begin(), all.end(),
                                 [&](const Candidate& c) { return c.breakable || m_session.world.still(m_session.world.address(c.target.slot)); }),
                  all.end());
        return all;
    }
    bool aim(Target target, Vec& at) override { return m_session.world.aim(target, at); }

    // As RAC3 and RAC2's own shotgun do it: without a collision mesh nothing meets it.
    void let_through(int slot) override {
        const std::uint32_t at = m_session.world.address(slot);
        if (at == 0) return;
        const openrac::Memory memory = m_session.mod.memory();
        const auto mesh = memory.read<std::uint32_t>(at + kMesh);
        if (mesh == 0) return;
        m_open.emplace_back(at + kMesh, mesh);
        memory.write(at + kMesh, std::uint32_t{0});
    }
    void solid() override {
        for (const auto& [at, mesh] : m_open) m_session.mod.memory().write(at, mesh);
        m_open.clear();
    }

    void hurt(const Body& victim, float damage, Vec from, Vec push) override {
        // One that another weapon has taken out of the game cannot be hurt any more.
        if (m_session.world.still(m_session.world.address(victim.slot))) return;
        m_session.post(m_weapon, from, {victim.slot, kPelletHit, damage, push});
    }

    bool spend() override { return m_session.framework->shoot(m_weapon) == ORW_OK; }

    void noise(Noise noise) override {
        m_sounds.play(m_session.mod, clip_of(noise, m_blaster.cannon()), m_blaster.stance().gun, m_session.view.eye);
    }

    // ---- for the mod ----

    void leave_level() override {
        m_blaster.clear();
        m_looks.clear();
        hush();
        m_motion.put_away();
        m_glow_prop.restart();
    }
    void enter_level() override { m_quads.restart(); }

    void idle() override {
        float frame[16];
        if (m_session.framework->model_frame(m_weapon, frame) != ORW_OK) m_glow_prop.hide(m_session.mod);
        hush();
    }

    void tick() override {
        orw_weapon_info info{};
        info.size = sizeof info;
        const bool known = m_session.framework->info(m_weapon, &info) == ORW_OK, held = known && info.in_hand != 0;
        const std::size_t level = std::clamp<std::size_t>(known ? info.level : 1, 1, kLevels) - 1;
        // The first tick in hand may come before the trigger's, without a place for the gun.
        const bool ready = held && length(m_blaster.stance().aim) > 0.5f;
        if (held) {
            m_session.hero.hold_in_both_hands();
        } else {
            m_blaster.put_away();
        }
        m_blaster.step(*this);

        const View& view = m_session.view;
        // Without a camera nothing can face it.
        if (m_quads.ready() && length(view.up) > 0.5f) {
            m_looks.tick(m_blaster, ready, level, {view.eye, view.forward, view.up}, m_session.particles);
        }
        m_quads.seen(m_looks.quads());
        if (m_blaster.charging()) {
            m_sounds.hold(m_session.mod, clip_of(Noise::Charge, m_blaster.cannon()), m_blaster.stance().gun, view.eye, m_hum);
        } else {
            hush();
        }
        m_blaster.done();
        tick_gun(held, level);
    }

    bool drawing() const override { return !m_looks.quads().empty(); }
    void draw() override { m_quads.draw(m_looks.quads()); }

    // Over the level, each frame.
    void draw_over(const openrac_overlay& overlay) const override {
        const float flash = m_looks.flash();
        if (flash <= 0.0f || !openrac::overlay_set_blend(&overlay, OPENRAC_OVERLAY_BLEND_ADD)) return;
        overlay.rect(overlay.context, 0.0f, 0.0f, 512.0f, 448.0f,
                     0xFFFFFF00u | static_cast<std::uint32_t>(std::lround(std::min(flash, 1.0f) * 255.0f)));
    }

private:
    // The kind of hit RAC3's and RAC2's shotguns post.
    static constexpr std::uint32_t kPelletHit = 0x10000;
    static constexpr std::uint32_t kMesh = 0x98;  // where a moby's collision mesh is named

    void hush() { Sounds::stop(m_session.mod, m_hum); }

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
        if (m_session.framework->model_animate(m_weapon, pose.clip, pose.seconds, 0) == ORW_OK && !gun.glow.empty()) {
            // Its model is as bright as OpenRAC goes, 255.
            m_glow_prop.show(m_session.mod, gun.glow, gun.scale, glow / 255.0f, pose.clip, pose.seconds);
        } else {
            m_glow_prop.hide(m_session.mod);
        }
    }

    Session& m_session;
    std::uint32_t m_weapon = 0;  // the framework's handle
    Blaster m_blaster;
    Looks m_looks;
    GameQuads m_quads;
    Sounds m_sounds;
    std::uint32_t m_hum = 0;  // the voice of its charge, 0 for none
    std::vector<std::pair<std::uint32_t, std::uint32_t>> m_open;  // where a mesh was taken from, and which
    std::vector<Gun> m_guns;
    GunMotion m_motion;
    GunGlow m_glow;
    HeldProp m_glow_prop;
};

}  // namespace rac3::shock_blaster
