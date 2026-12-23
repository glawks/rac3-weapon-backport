// SPDX-License-Identifier: GPL-3.0-or-later
// Finds the Custom Weapon Framework, registers each weapon that is switched on, and runs what they
// share: the hero's firing pose, the targets, the missiles and their hits.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "openrac/mod.hpp"

#include "custom-weapon-framework/service.h"
#include "shared/balance_mode.hpp"
#include "shared/camera.hpp"
#include "shared/damage.hpp"
#include "shared/enemy_fades.hpp"
#include "shared/game_enemies.hpp"
#include "shared/game_light.hpp"
#include "shared/game_particles.hpp"
#include "shared/game_world.hpp"
#include "shared/held_prop.hpp"
#include "shared/hero.hpp"
#include "shared/markers.hpp"
#include "shared/missile_looks.hpp"
#include "shared/missiles.hpp"
#include "shared/ray_props.hpp"
#include "shared/rumble.hpp"
#include "shared/sounds.hpp"
#include "shared/targeting.hpp"
#include "weapons/ry3no/assets.hpp"
#include "weapons/ry3no/deaths.hpp"
#include "weapons/ry3no/effects.hpp"
#include "weapons/ry3no/gun.hpp"
#include "weapons/ry3no/ry3no.hpp"

namespace {

using rac3::BalanceMode;
using rac3::ry3no::Noise;

constexpr const char* kModId = "rac3-weapons";

// start_equipped_item_animation (rac2-decomp func_L00_002AF568), which each level's program has a copy
// of. Its name on each disc comes from OpenRAC's release_names.json. Null when the port has none.
using StartPose = void (*)();
StartPose find_start_pose(const openrac::Mod& mod) {
    const std::string disc(mod.version());
    if (disc == "ntsc") return mod.function<StartPose>("func_L00_002AF568");
    if (disc == "ntsc2") return mod.function<StartPose>("func_L00_002AF5E0");
    // The port spells some PAL functions with FUN_, the address being the same.
    if (const StartPose found = mod.function<StartPose>("func_L00_002AF458")) return found;
    return mod.function<StartPose>("FUN_L00_002AF458");
}

class Play final : public rac3::ry3no::Game {
public:
    Play(openrac::Mod& mod, std::uint32_t hero)
        : m_mod(mod), m_hero(mod.api().memory, hero), m_world(mod, m_hero), m_camera(mod), m_particles(mod, m_camera), m_effects(m_particles),
          m_deaths(m_particles), m_enemies(mod, m_hero, m_world), m_fades(m_enemies),
          m_light(mod), m_motion(mod.version() == "pal"), m_glow(mod.version() == "pal"),
          m_start_pose(find_start_pose(mod)), m_seconds(mod.version() == "pal" ? 1.0f / 50.0f : 1.0f / 60.0f) {
        if (m_start_pose == nullptr) mod.error("no firing pose: this OpenRAC has no start_equipped_item_animation");
    }

    bool may_fire() override { return m_hero.may_fire(); }
    bool aiming() override { return m_hero.in_first_person(); }

    bool muzzle(rac3::Vec offset, rac3::Vec& from, rac3::Vec& direction) override {
        rac3::View view;
        if (m_hero.in_first_person() && m_camera.view(view)) {
            // As both games do: a little below and right of the eye, towards what is in the middle of
            // the view, up to 30 ahead.
            from = view.eye + view.up * -0.2f + view.left * -0.25f;
            rac3::Contact aim{view.eye + view.forward * 30.0f};
            m_world.shot(view.eye, aim.point, aim);
            direction = rac3::unit(aim.point - from, view.forward);
            keep_out_of_walls(view.eye, from);
            return true;
        }
        rac3::Vec gun, along;
        // The gun's own place, at the muzzle's height.
        if (!m_hero.muzzle(offset, from, direction) || !m_hero.muzzle({0.0f, 0.0f, offset.z}, gun, along)) return false;
        keep_out_of_walls(gun, from);
        return true;
    }

    bool gun_turns() override { return m_hero.gun_turns(); }

    std::vector<rac3::Candidate> targets(const rac3::Cone& cone, std::size_t most) override {
        // From the gun's own place, along his aim or its barrel.
        rac3::Vec gun, along;
        if (!m_hero.muzzle({}, gun, along)) return {};
        m_candidates = m_world.candidates();
        return rac3::pick_targets(gun, along, cone, m_candidates, most,
                                  [&](const rac3::Candidate& c) { return m_world.sees(gun, c); });
    }

    // As both games look for one: within 1 of a point 1 ahead of the gun and 0.275 to its side.
    bool breakable_at_muzzle(rac3::Candidate& found) override {
        rac3::Vec from, along;
        if (!m_hero.muzzle({0.275f, -1.0f, 0.0f}, from, along)) return false;
        for (const rac3::Candidate& c : m_candidates) {
            if (!c.breakable || rac3::length(c.aim - from) > 1.0f + c.radius) continue;
            found = c;
            return true;
        }
        return false;
    }

    void mark(const std::vector<rac3::Candidate>& targets) override {
        m_marked = targets;
        m_hero.hold_lancer_targeting();  // it would add a mark of its own
    }

    void fired(std::size_t level, rac3::Vec muzzle) override {
        rac3::Vec from, along;
        if (!m_hero.muzzle(muzzle, from, along)) return;
        m_muzzle = muzzle;
        m_motion.fired();
        m_effects.muzzle(level, from, m_hero.aim(), m_hero.moves() * (1.0f / m_seconds));
        play(level == 0 ? Noise::FirstLaunch : Noise::LaterLaunch, from);
        if (level + 1 == rac3::ry3no::kLevels) play(Noise::Charge, m_hero.position());
        m_rumble.start(rac3::ry3no::kRumble, rac3::ry3no::rumble_ticks(m_mod.version() == "pal"));
    }

    bool recoiling() override { return m_motion.recoiling(); }

    void click() override {
        rac3::Vec gun, along;
        if (m_hero.muzzle({}, gun, along)) play(Noise::Empty, gun);
    }

    rac3::Vec rally(float ahead, float up) override { return m_hero.ahead(ahead, up); }

    void start_firing_pose() override {
        if (m_start_pose != nullptr) m_start_pose();
    }
    void hold_firing_pose() override { m_hero.hold_firing_pose(); }

    rac3::Missiles& missiles() { return m_missiles; }
    rac3::ry3no::Strikes& strikes() { return m_strikes; }

    void use(const orw_service_v1& framework, std::uint32_t weapon) { m_framework = &framework, m_weapon = weapon; }

    // What it is drawn and heard with, before the first level.
    void use(const rac3::ry3no::Assets& assets) {
        m_styles = assets.missiles;
        m_guns = assets.guns;
        m_rays.use(assets.ray);
        for (const rac3::ry3no::Clip& c : assets.noises) m_sounds.add(m_mod, c.files, c.range);
    }

    // Over the level, each frame.
    void draw_over(const openrac_overlay& overlay) const {
        const float flash = m_strikes.flash();
        if (flash <= 0.0f || !openrac::overlay_set_blend(&overlay, OPENRAC_OVERLAY_BLEND_ADD)) return;
        overlay.rect(overlay.context, 0.0f, 0.0f, 512.0f, 448.0f,
                     0xFFFFFF00u | static_cast<std::uint32_t>(std::lround(flash * 255.0f)));
    }

    // After each game tick.
    void tick() {
        const openrac_play_status status = m_mod.play_status();
        if (status.loads != m_loads) {
            m_missiles.clear();
            m_strikes.clear();
            m_effects.clear();
            m_deaths.clear();
            m_fades.clear();
            m_enemies.clear();
            m_motion.put_away();
            m_light.forget();
            m_glow_prop.restart();
            m_rumble.stop();
        }
        if (status.phase != OPENRAC_PLAY_PLAYING) {
            if (!gun_shown()) m_glow_prop.hide(m_mod);
            m_rumble.stop();
            tick_rumble();
            return;
        }
        if (status.loads != m_loads) {
            m_loads = status.loads;
            m_looks.restart(m_mod, m_styles);
            m_markers.restart(m_mod);
            m_rays.restart(m_mod);
            log_ryno2();
        }
        // Marked anew each tick the gun is in hand.
        m_markers.draw(m_mod, m_camera, m_marked, m_seconds);
        m_marked.clear();
        // Without a camera only the way some of the effects face differs.
        if (!m_camera.view(m_view)) m_view = {m_hero.position(), {1.0f, 0.0f, 0.0f}, {}, {}};
        m_effects.tick(m_seconds);
        tick_gun();
        tick_rumble();
        tick_strikes();
        tick_missiles();
        // After this tick's kills, so that theirs start at once.
        m_fades.tick(m_seconds);
        m_deaths.tick(m_seconds, m_fades.all(), m_view.eye, [this](rac3::Vec at) {
            rac3::Vec ground;
            const rac3::Vec up = {0.0f, 0.0f, 0.5f}, down = {0.0f, 0.0f, 30.0f};
            return m_world.ground(at + up, at - down, ground) ? ground.z : at.z - down.z;
        });
    }

private:
    struct End {
        rac3::Missile missile;
        rac3::Contact contact;
    };

    void tick_missiles() {
        if (m_missiles.all().empty()) return;
        // Where waiting missiles leave from: the last muzzle, once he has put the gun away. RAC3 has
        // them leave from the gun's own place, which is his hand; the owner wants the barrel.
        const auto waits = [](const rac3::Missile& m) { return m.waiting(); };
        rac3::Vec from, along;
        if (std::any_of(m_missiles.all().begin(), m_missiles.all().end(), waits) && muzzle(m_muzzle, from, along)) m_gun = from;
        m_ended.clear();
        m_missiles.tick(m_seconds, m_hero.position(), m_gun, m_world,
                        [this](const rac3::Missile& m, const rac3::Contact& c) { m_ended.push_back({m, c}); },
                        [this](const rac3::Missile& m) {
                            m_looks.release(m_mod, m);
                            // RAC3's V1 missiles also go off where the level's space ends.
                            if (m.outside && m.level == 0) m_effects.blast(m.level, m.position, m_view.eye);
                        });
        m_looks.draw(m_mod, m_missiles.all(), m_styles, m_view.eye, m_seconds);
        for (const rac3::Missile& m : m_missiles.all()) {
            if (!m.waiting()) m_effects.smoke(m.level, m.before, m.position, m.speed * m_seconds);
        }
        if (m_ended.empty()) return;
        const std::vector<rac3::Body> bodies = m_world.bodies();
        for (const End& end : m_ended) {
            show_end(end, bodies);
            for (const rac3::Hit& hit : rac3::hits_of(end.missile, end.contact, bodies)) {
                if (end.missile.level > 0 && kill(end.missile.warhead.weapon, end.contact.point, hit, rac3::ry3no::kBurn)) continue;
                post(end.missile.warhead.weapon, end.contact.point, hit);
            }
        }
    }

    // Whether the framework has the gun's model in his hand.
    bool gun_shown() const {
        float frame[16];
        return m_framework != nullptr && m_framework->model_frame(m_weapon, frame) == ORW_OK;
    }

    // The gun's movements, its glow and the light at its muzzle.
    void tick_gun() {
        orw_weapon_info info{};
        info.size = sizeof info;
        rac3::Vec from, along;
        if (m_framework == nullptr || m_framework->info(m_weapon, &info) != ORW_OK || !info.in_hand || info.level < 1 ||
            info.level > m_guns.size() || !m_hero.muzzle(m_muzzle, from, along)) {
            m_motion.put_away();
            m_light.out();
            m_glow_prop.hide(m_mod);
            return;
        }
        const rac3::ry3no::Gun& gun = m_guns[info.level - 1];
        const auto pose = m_motion.tick(gun, m_seconds, static_cast<float>(m_hero.drawn()) * m_seconds);
        const float glow = m_glow.tick(m_hero.drawn());
        if (!gun.model.empty() && m_framework->model_animate(m_weapon, pose.clip, pose.seconds, 0) == ORW_OK) {
            // Its model is as bright as OpenRAC goes, 255.
            m_glow_prop.show(m_mod, gun.glow, gun.scale, glow / 255.0f, pose.clip, pose.seconds);
        } else {
            m_glow_prop.hide(m_mod);
        }
        if (m_motion.lit()) {
            const float red = m_motion.brightness();
            m_light.shine(from + along + m_hero.up() * 0.3f, 8.0f, red, red * 0.8f, red * 0.5f);
        } else {
            m_light.out();
        }
    }

    // The first controller's motors, by the player's own rumble setting.
    void tick_rumble() {
        const rac3::Rumble::Motors now = m_rumble.tick();
        // OpenRAC keeps a command for a fifth of a second, so the last one is taken back.
        if (now.large > 0 || m_rumbled) m_mod.set_motors(0, now.small ? 1 : 0, now.large);
        m_rumbled = now.large > 0;
    }

    void play(Noise noise, rac3::Vec from) { m_sounds.play(m_mod, static_cast<std::size_t>(noise), from, m_view.eye); }

    // V1's always goes off. From V2 on (func_L01_003DDDA8) only for what is no enemy within its
    // reach, or when there is nothing there: an enemy just takes the hit.
    void show_end(const End& end, const std::vector<rac3::Body>& bodies) {
        const rac3::Missile& m = end.missile;
        m_effects.smoke(m.level, m.before, end.contact.point, m.speed * m_seconds);
        if (m.level == 0) {
            play(Noise::FirstBlast, end.contact.point);
        } else {
            bool enemies = false, others = false;
            for (const rac3::Body& b : bodies) {
                if (rac3::length(b.centre - end.contact.point) > m.warhead.radius + b.radius) continue;
                (b.enemy ? enemies : others) = true;
            }
            if (enemies && !others) return;
        }
        m_effects.blast(m.level, end.contact.point, m_view.eye);
    }

    // The RYNOCIRATOR's strikes and their rays.
    void tick_strikes() {
        m_strikes.tick(m_seconds, m_view.eye, [&](const rac3::ry3no::Strike& s) { strike(s, m_view); });
        std::vector<rac3::Vec> ways;
        for (const rac3::ry3no::Ray& r : m_strikes.rays()) ways.push_back(r.along);
        // RAC3's 0x204080FF: orange, a quarter strong.
        const float colour[4] = {2.0f, 1.0f, 0.5f, 0.25f};
        m_rays.draw(m_mod, m_strikes.rays_from(), ways, m_strikes.ray_length(), m_view.eye, colour);
    }

    // On every enemy around it, if it sees the best of them.
    void strike(const rac3::ry3no::Strike& s, const rac3::View& view) {
        std::vector<rac3::Candidate> enemies;
        for (const rac3::Candidate& c : m_world.candidates()) {
            if (!c.breakable) enemies.push_back(c);
        }
        const rac3::Vec to_eye = rac3::unit(view.eye - s.place);
        const rac3::Vec shove = rac3::unit(rac3::cross({0.0f, 0.0f, 1.0f}, to_eye));
        for (const rac3::Candidate& c :
             rac3::pick_targets(s.place, view.forward, rac3::ry3no::kStrikeCone, enemies, rac3::ry3no::kStrikeTargets,
                                [&](const rac3::Candidate& e) { return m_world.sees(s.place, e); })) {
            const rac3::Hit hit = {c.target.slot, rac3::kSplashHit, s.damage, shove};
            if (c.health <= s.damage) play(Noise::Strike, m_hero.position());
            if (!kill(s.weapon, c.aim, hit, rac3::ry3no::kDust)) post(s.weapon, c.aim, hit);
        }
    }

    // RAC3 starts a missile at the wall when one stands between the gun and its muzzle, and has it go
    // off there. Starting it just short of that wall has its first tick do the same.
    void keep_out_of_walls(rac3::Vec gun, rac3::Vec& muzzle) {
        rac3::Contact wall;
        if (m_world.shot(gun, muzzle, wall)) muzzle = wall.point - rac3::unit(muzzle - gun) * 0.05f;
    }

    // What RAC2 mode's damage is measured against: 100 (balance_rac2.hpp).
    void log_ryno2() {
        const std::uint32_t record = m_mod.weapon_record(44);
        if (m_logged || record == 0) return;
        m_logged = true;
        m_mod.info("for balance: RAC2's RYNO II does " + std::to_string(m_mod.memory().read<float>(record + 0x70)) +
                   " damage a rocket");
    }

    // An enemy that `hit` kills burns away or turns to dust, as func_L01_003DDDA8 and func_L01_0040A8C0
    // have it. False when it takes the hit as any other.
    bool kill(std::uint32_t weapon, rac3::Vec p, rac3::Hit hit, rac3::ry3no::Death death) {
        if (const rac3::Target whole = m_enemies.whole(hit.slot); whole && m_fades.has(whole)) return true;
        const rac3::Target enemy = m_enemies.doomed(hit.slot, hit.damage);
        if (!enemy || m_fades.full()) return false;
        rac3::Fading f;
        f.enemy = enemy;
        f.kind = death;
        f.tint = death == rac3::ry3no::kDust ? rac3::ry3no::kDustTint : rac3::ry3no::kBurnTint;
        f.place = m_enemies.place(enemy);
        f.shapes = m_enemies.shapes(enemy);
        // The framework notes whose kill it will be from the hit. Held still, the enemy never reads it.
        hit.slot = enemy.slot;
        return post(weapon, p, hit) && m_fades.start(std::move(f));
    }

    // Through the framework, so that the kill is the weapon's even after a switch.
    bool post(std::uint32_t weapon, rac3::Vec p, const rac3::Hit& hit) {
        if (m_framework == nullptr) return false;
        orw_hit h{};
        h.size = sizeof h;
        h.victim = hit.slot;
        h.attacker = -1;  // the gun in the hero's hands
        h.mask = hit.mask;
        h.damage = hit.damage;
        const rac3::Vec v = hit.direction;
        h.position[0] = p.x, h.position[1] = p.y, h.position[2] = p.z;
        h.velocity[0] = v.x, h.velocity[1] = v.y, h.velocity[2] = v.z;
        const std::int32_t result = m_framework->post_hit_ex(weapon, &h);
        if (result != ORW_E_UNAVAILABLE) return result == ORW_OK;
        // His hands are empty (or the victim is gone): the hit still lands, as his own.
        h.attacker = m_mod.moby_slot_of(m_hero.body());
        return h.attacker >= 0 && m_framework->post_hit_ex(weapon, &h) == ORW_OK;
    }

    openrac::Mod& m_mod;
    rac3::Hero m_hero;
    rac3::GameWorld m_world;
    rac3::Camera m_camera;
    rac3::View m_view;  // this tick's
    rac3::GameParticles m_particles;
    rac3::ry3no::Effects m_effects;
    rac3::ry3no::Deaths m_deaths;
    rac3::GameEnemies m_enemies;
    rac3::EnemyFades m_fades;
    rac3::Sounds m_sounds;
    std::vector<rac3::ry3no::Gun> m_guns;
    rac3::GameLight m_light;
    rac3::ry3no::GunMotion m_motion;
    rac3::ry3no::GunGlow m_glow;
    rac3::HeldProp m_glow_prop;
    rac3::Rumble m_rumble;
    bool m_rumbled = false;
    rac3::Vec m_muzzle;  // in the gun's own axes
    const orw_service_v1* m_framework = nullptr;
    std::uint32_t m_weapon = 0;  // the RY3NO
    StartPose m_start_pose;
    float m_seconds;  // in a game tick
    std::uint32_t m_loads = 0;
    bool m_logged = false;
    rac3::Vec m_gun;  // its muzzle
    rac3::Missiles m_missiles;
    std::vector<End> m_ended;  // on something, this tick
    std::vector<rac3::MissileStyle> m_styles;
    rac3::MissileLooks m_looks;
    std::vector<rac3::Candidate> m_candidates, m_marked;
    rac3::Markers m_markers{"assets/marker.glb"};
    rac3::ry3no::Strikes m_strikes;
    rac3::RayProps m_rays{"assets/ray.glb"};
};
std::unique_ptr<Play> g_play;

BalanceMode balance_setting(const openrac::Mod& mod, const char* key) {
    return mod.setting<std::string>(key) == "rac3" ? BalanceMode::Rac3 : BalanceMode::Rac2;
}

const char* name_of(BalanceMode mode) { return mode == BalanceMode::Rac3 ? "RAC3" : "RAC2"; }

// The framework's table, or null (with the reason in the log) when this mod cannot use it.
const orw_service_v1* find_framework(const openrac::Mod& mod) {
    std::uint32_t version = 0;
    const auto* framework = mod.service<orw_service_v1>(ORW_SERVICE_NAME, ORW_SERVICE_VERSION, &version);
    if (framework == nullptr) {
        mod.error("no weapons added: the Custom Weapon Framework's service was not found. "
                  "Install Custom Weapon Framework 0.61.0 or later and switch it on.");
        return nullptr;
    }
    if (version != ORW_SERVICE_VERSION || framework->size < sizeof(orw_service_v1)) {
        mod.error("no weapons added: this Custom Weapon Framework offers service version " + std::to_string(version) +
                  " with a table of " + std::to_string(framework->size) + " bytes. This mod needs version " +
                  std::to_string(ORW_SERVICE_VERSION) + " with at least " + std::to_string(sizeof(orw_service_v1)) +
                  " bytes (framework 0.61.0).");
        return nullptr;
    }
    return framework;
}

// RAC3's own pictures, missiles and sounds where the player has that game, and this mod's where not.
rac3::ry3no::Assets ry3no_assets(const openrac::Mod& mod) {
    namespace fs = std::filesystem;
    std::string data;
    const int found = mod.game_data_dir("rac3", data);
    const fs::path folder = fs::u8path(mod.plugins_folder()) / kModId;
    std::error_code ignored;
    if (found <= 0 || !fs::exists(folder / "openrac-mod.json", ignored)) {
        mod.info(found == 0  ? "RY3NO: Ratchet & Clank 3 is not installed in OpenRAC, so this mod's own looks and sounds are used"
                 : found < 0 ? "RY3NO: this OpenRAC cannot say where Ratchet & Clank 3's data is, so this mod's own looks are used"
                             : "RY3NO: cannot find this mod's own folder, so its own looks and sounds are used");
        return rac3::ry3no::own_assets();
    }
    return rac3::ry3no::rac3_assets(fs::u8path(data), folder, [&](const std::string& line) { mod.info(line); });
}

void add_ry3no(const openrac::Mod& mod, const orw_service_v1& framework) {
    if (!mod.setting<bool>("ry3no_enabled")) {
        mod.info("RY3NO: switched off in the settings. Its saved ammo and XP are kept.");
        return;
    }
    const rac3::ry3no::Assets assets = ry3no_assets(mod);
    g_play->use(assets);
    const BalanceMode mode = balance_setting(mod, "ry3no_balance");
    std::uint32_t weapon = 0;
    const std::int32_t result = rac3::ry3no::register_weapon(framework, mode, assets, *g_play, g_play->missiles(),
                                                              g_play->strikes(), weapon);
    if (result != ORW_OK) {
        mod.error("RY3NO: the framework refused it (" + std::to_string(result) + "). Its own log line says why.");
        return;
    }
    g_play->use(framework, weapon);
    mod.info("RY3NO: registered as weapon " + std::to_string(weapon) + " with " + name_of(mode) + " balance");
}

void load(openrac::Mod& mod) {
    if (!mod.has_services()) throw openrac::Error("this OpenRAC has no services between mods (interface 1.42)");
    const std::uint32_t hero = rac3::hero_address(mod.version());
    if (hero == 0) throw openrac::Error("unknown Going Commando disc: " + std::string(mod.version()));
    g_play = std::make_unique<Play>(mod, hero);
    mod.on_frame([] { g_play->tick(); });
    // Has OpenRAC's menu show the player's rumble settings for it.
    if (!mod.set_motors(0, 0, 0)) mod.info("no rumble: this OpenRAC has no controller motors for mods here");
    if (!mod.on_overlay([](void*, const openrac_overlay* overlay) { g_play->draw_over(*overlay); })) {
        mod.error("the RYNOCIRATOR's white flash will be missing: this OpenRAC draws nothing over the level");
    }
    mod.on_mods_loaded([&mod] {
        if (const orw_service_v1* framework = find_framework(mod)) add_ry3no(mod, *framework);
    });
}

}  // namespace

OPENRAC_MOD_CPP("rac3-weapons", "0.14.0", load)
