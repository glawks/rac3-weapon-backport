// SPDX-License-Identifier: GPL-3.0-or-later
// The Plasma Whip in the running game: his strikes, what it touches there, the handle in his hand or thrown, and how all of
// it looks and sounds.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include "shared/blast.hpp"
#include "shared/game_light.hpp"
#include "shared/game_quads.hpp"
#include "shared/held_prop.hpp"
#include "shared/session.hpp"
#include "shared/shapes.hpp"
#include "shared/sounds.hpp"
#include "shared/weapon.hpp"
#include "weapons/plasma_whip/assets.hpp"
#include "weapons/plasma_whip/looks.hpp"
#include "weapons/plasma_whip/moves.hpp"
#include "weapons/plasma_whip/plasma_whip.hpp"
#include "weapons/plasma_whip/whip.hpp"

namespace rac3::plasma_whip {

class Play final : public Game, public Field, public Weapon {
public:
    explicit Play(Session& session)
        : m_session(session), m_pace{session.pal()}, m_handler(session.pal()), m_whip(session.pal()), m_moves(session.mod, session.hero),
          m_looks(m_pace), m_blasts(session.particles), m_quads(session.mod), m_light(session.mod) {}

    // Registers it with the framework, drawn and heard with `assets`. Returns ORW_OK or ORW_E_*.
    std::int32_t add(BalanceMode mode, const Assets& assets) {
        m_balance = &balance(mode);
        m_handle = assets.handle, m_link = assets.link, m_tip = assets.tip;
        m_links = std::make_unique<Shapes>(m_link.mesh);
        m_tips = std::make_unique<Shapes>(m_tip.mesh);
        m_thrown = std::make_unique<Shapes>(m_handle.whole);
        for (const Sound& s : assets.sounds) m_sounds.add(m_session.mod, {s.file}, s.range);
        if (!m_quads.use(assets.pictures)) {
            m_session.mod.info("Plasma Whip effects: RAC3's pictures are too large, so this mod's own are used");
            m_quads.use(own_pictures());
        }
        return register_weapon(*m_session.framework, mode, assets, *this, m_handler, m_weapon);
    }

    // ---- for the trigger ----

    bool playing() override { return m_session.playing(); }
    void hide_stock_targeting() override { m_session.hero.hold_lancer_targeting(); }
    Stance stance() override { return m_moves.stance(m_session.hero.in_first_person(), (m_session.buttons & OPENRAC_PAD_R1) != 0); }
    bool thrown() override { return m_whip.thrown(); }
    bool spend() override { return m_session.framework->shoot(m_weapon) == ORW_OK; }
    void strike(State how) override {
        if (m_moves.strike(how)) return;
        m_session.start_firing_pose();
        m_whip.swing_alone();
    }
    void toss(bool looking) override {
        // The game has a throw of its own only for the wrench, and ends it at once with anything else in hand.
        m_session.start_firing_pose();
        m_whip.toss(looking ? m_session.hero.aim() : m_session.hero.forward());
    }
    void swish(std::size_t level) override { noise(swing_of(level), m_hand.at); }
    void click() override { noise(Clip::Empty, m_hand.at); }

    // ---- for the whip ----

    bool shot(Vec from, Vec to, Contact& contact) override { return m_session.world.shot(from, to, contact); }
    bool ground(Vec from, Vec to, Vec& at) override { return m_session.world.ground(from, to, at); }
    bool floor(Vec above, float& height) override {
        Vec at;
        if (!m_session.world.ground(above, above - Vec{0.0f, 0.0f, 4.0f}, at)) return false;
        height = at.z;
        return true;
    }
    bool wall(Vec from, Vec to) override {
        Contact contact;
        return m_session.world.wall(from, to, contact);
    }
    std::vector<Body> bodies() override { return m_session.world.bodies(); }
    std::uint32_t identity(int slot) override {
        const std::uint32_t at = m_session.world.address(slot);
        return at != 0 ? m_session.world.identity(at) : 0;
    }
    void hurt(const Body& victim, float damage, Vec from, Vec push, std::uint32_t kind) override {
        // One that another weapon has taken out of the game cannot be hurt any more.
        const std::uint32_t at = m_session.world.address(victim.slot);
        if (at == 0 || m_session.world.still(at)) return;
        m_session.post(m_weapon, from, {victim.slot, kind, damage, push});
    }

    // ---- for the mod ----

    void leave_level() override {
        m_whip.clear();
        m_looks.clear();
        m_blasts.clear();
        m_light.forget();
        quiet();
        for (const auto& shapes : {&m_links, &m_tips, &m_thrown}) (*shapes)->forget();
        m_glow_prop.restart();
        m_was_held = false;
        show_in_hand(true);
    }
    void enter_level() override {
        for (const auto& shapes : {&m_links, &m_tips, &m_thrown}) (*shapes)->restart(m_session.mod);
        m_quads.restart();
    }

    void idle() override {
        quiet();
        float frame[16];
        if (m_session.framework->model_frame(m_weapon, frame) != ORW_OK) m_glow_prop.hide(m_session.mod);
    }

    void tick() override {
        orw_weapon_info info{};
        info.size = sizeof info;
        const bool known = m_session.framework->info(m_weapon, &info) == ORW_OK;
        Whip::Now now;
        now.held = known && info.in_hand != 0 && take_hand();
        now.level = std::clamp<std::size_t>(known ? info.level : 1, 1, kLevels) - 1;
        Hero& hero = m_session.hero;
        if (now.held) {
            hero.hold_as_the_wrench();
        } else if (m_was_held) {
            hero.hold_as_a_gun();
        }
        m_was_held = now.held;
        now.hand = m_hand;
        now.chest = hero.ahead(0.0f, 0.0f);
        now.forward = hero.forward();
        now.stance = stance();
        if (now.held && now.stance.state == kCombo) m_moves.hurry();
        m_whip.step(now, *m_balance, *this);

        const bool away = now.held && m_whip.thrown();
        show_in_hand(!away);
        const bool seen = now.held && visible(now.stance, info.ammo, away);
        show(now, seen, away);
        sound(now, seen);
        shine(now, seen);

        const View& view = m_session.view;
        if (!m_whip.touches().empty()) {
            if (!away) m_session.rumble.start(kRumble, 5);
            if (m_hit_wait == 0) noise(Clip::Hit, m_whip.touches().front().at), m_hit_wait = m_pace.ticks(6);
        }
        if (m_hit_wait > 0) --m_hit_wait;
        // Without a camera nothing can face it.
        if (m_quads.ready() && length(view.up) > 0.5f) {
            m_looks.start({view.eye, view.forward, view.up});
            m_looks.whip(m_whip, now.level, seen);
            m_looks.cuts(m_whip.cuts().all());
            m_looks.eruptions(m_whip.eruptions(), m_blasts);
            m_looks.finish();
        }
        m_blasts.tick(view.eye);
        m_quads.seen(m_looks.quads());
    }

    bool drawing() const override { return !m_looks.quads().empty(); }
    void draw() override { m_quads.draw(m_looks.quads()); }

private:
    static constexpr int kRumble = 100;  // both motors, of 255, for five ticks

    void noise(Clip clip, Vec at) { m_sounds.play(m_session.mod, static_cast<std::size_t>(clip), at, m_session.view.eye); }

    // The hand's place and axes: what he holds has them as its own. False with nothing there.
    bool take_hand() {
        const Hero& hero = m_session.hero;
        Vec x, y, z, along;
        if (!hero.muzzle({}, m_hand.at, along) || !hero.muzzle({1.0f, 0.0f, 0.0f}, x, along)) return false;
        hero.muzzle({0.0f, 1.0f, 0.0f}, y, along), hero.muzzle({0.0f, 0.0f, 1.0f}, z, along);
        m_hand.x = unit(x - m_hand.at), m_hand.y = unit(y - m_hand.at, {0.0f, 1.0f, 0.0f}), m_hand.z = unit(z - m_hand.at, {0.0f, 0.0f, 1.0f});
        return true;
    }

    // Not where he cannot use it, not in first person unless it is thrown, and not for long without ammo.
    bool visible(const Stance& s, int ammo, bool away) {
        m_dry = ammo > 0 || away ? 0 : std::min(m_dry + 1, m_pace.ticks(300));
        if (away) return true;
        return !s.locked && !s.looking && m_dry < m_pace.ticks(300);
    }

    // Takes the framework's model of the handle out of his hand while it flies, and puts it back: a mod cannot hide it.
    void show_in_hand(bool shown) {
        if (shown == m_in_hand) return;
        constexpr float kNowhere[3] = {0.0f, 0.0f, 0.0f};
        if (m_session.framework->set_model_placement(m_weapon, shown ? 1.0f : 0.001f, kNowhere, kNowhere) == ORW_OK) m_in_hand = shown;
    }

    void show(const Whip::Now& now, bool seen, bool away) {
        const openrac::Mod& mod = m_session.mod;
        for (const auto& shapes : {&m_links, &m_tips, &m_thrown}) (*shapes)->begin();
        if (seen) {
            const bool last = now.level + 1 == kLevels;
            // Their colours, of 128. V5's are black, and not light.
            const Vec colour = last ? Vec{} : now.level < 2 ? Vec{1.492f, 0.5f, 0.25f} : Vec{0.25f, 0.5f, 1.492f};
            const auto& links = m_whip.rope().links();
            for (std::size_t i = 0; i < kLinks; ++i) {
                const Shape& shape = i + 1 == kLinks ? m_tip : m_link;
                const Vec x = links[i].along, side = unit(cross({0.0f, 0.0f, 1.0f}, x), {0.0f, 1.0f, 0.0f});
                const Vec y = now.stance.state == kCombo ? side : cross(x, side);  // a quarter round at rest
                (i + 1 == kLinks ? m_tips : m_links)->tinted(mod, static_cast<std::uint32_t>(i), links[i].at, x * shape.scale, y * shape.scale,
                                                              cross(x, y) * shape.scale, colour, !last);
            }
        }
        if (away) {
            const Grip& g = m_whip.handle();
            m_thrown->show(mod, 0, g.at, g.x * m_handle.scale, g.y * m_handle.scale, g.z * m_handle.scale);
        }
        for (const auto& shapes : {&m_links, &m_tips, &m_thrown}) (*shapes)->end(mod);
        // What glows on the handle: whip_rope_spawn gives it 0x40, 0x10 and 0x80. Its model is as bright as OpenRAC goes, 255.
        if (now.held && !away && !m_handle.glow.empty()) {
            m_glow_prop.show(mod, m_handle.glow, m_handle.scale, {64 / 255.0f, 16 / 255.0f, 128 / 255.0f}, 0, 0.0f);
        } else {
            m_glow_prop.hide(mod);
        }
    }

    void sound(const Whip::Now& now, bool seen) {
        const Vec ear = m_session.view.eye;
        const std::size_t hum = static_cast<std::size_t>(hum_of(now.level));
        if (!seen || hum != m_hum_clip) Sounds::stop(m_session.mod, m_hum);
        m_hum_clip = hum;
        if (seen) m_sounds.hold(m_session.mod, hum, m_whip.rope().start(), ear, m_hum);
        const auto& cuts = m_whip.cuts().all();
        if (cuts.empty()) {
            Sounds::stop(m_session.mod, m_wave);
        } else {
            m_sounds.hold(m_session.mod, static_cast<std::size_t>(Clip::Wave), cuts.back().at, ear, m_wave);
        }
    }
    void quiet() {
        Sounds::stop(m_session.mod, m_hum);
        Sounds::stop(m_session.mod, m_wave);
    }

    void shine(const Whip::Now& now, bool seen) {
        if (!seen) {
            m_light.out();
            return;
        }
        m_pulse = std::fmod(m_pulse + m_pace.a_tick(m_random.between(160.0f, 800.0f) * 0.017453292f), 20.0f * 3.1415927f);
        const float reach = std::sin(m_pulse * 0.1f) * 0.5f + 4.0f;
        const std::uint32_t colour = between_colours(now.level < 2 ? 0x2055FF : 0xFF5520, now.level < 2 ? 0x5585FF : 0xFF8555, std::sin(m_pulse) * 0.5f + 0.5f);
        const auto part = [&](int shift) { return static_cast<float>(colour >> shift & 0xFF) / 128.0f; };
        m_light.shine(m_whip.handle_at(now.hand), reach, part(0), part(8), part(16));
    }

    Session& m_session;
    Pace m_pace;
    std::uint32_t m_weapon = 0;  // the framework's handle
    const Balance* m_balance = nullptr;
    Handler m_handler;
    Whip m_whip;
    Moves m_moves;
    Looks m_looks;
    Blasts m_blasts;
    GameQuads m_quads;
    GameLight m_light;
    Sounds m_sounds;
    Handle m_handle;
    Shape m_link, m_tip;
    std::unique_ptr<Shapes> m_links, m_tips, m_thrown;
    HeldProp m_glow_prop;
    Random m_random{13};
    Grip m_hand;
    bool m_was_held = false, m_in_hand = true;
    int m_dry = 0, m_hit_wait = 0;  // ticks
    float m_pulse = 0.0f;
    std::uint32_t m_hum = 0, m_wave = 0;  // voices
    std::size_t m_hum_clip = 0;
};

}  // namespace rac3::plasma_whip
