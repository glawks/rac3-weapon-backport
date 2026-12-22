// SPDX-License-Identifier: GPL-3.0-or-later
// Finds the Custom Weapon Framework, registers each weapon that is switched on, and runs what they
// share: the hero's firing pose, the targets, the missiles and their hits.
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "openrac/mod.hpp"

#include "custom-weapon-framework/service.h"
#include "shared/balance_mode.hpp"
#include "shared/camera.hpp"
#include "shared/damage.hpp"
#include "shared/game_world.hpp"
#include "shared/hero.hpp"
#include "shared/markers.hpp"
#include "shared/missile_props.hpp"
#include "shared/missiles.hpp"
#include "shared/ray_props.hpp"
#include "shared/targeting.hpp"
#include "weapons/ry3no/ry3no.hpp"

namespace {

using rac3::BalanceMode;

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
        : m_mod(mod), m_hero(mod.api().memory, hero), m_world(mod, m_hero), m_camera(mod), m_start_pose(find_start_pose(mod)),
          m_seconds(mod.version() == "pal" ? 1.0f / 50.0f : 1.0f / 60.0f) {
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

    rac3::Vec rally(float ahead, float up) override { return m_hero.ahead(ahead, up); }

    void start_firing_pose() override {
        if (m_start_pose != nullptr) m_start_pose();
    }
    void hold_firing_pose() override { m_hero.hold_firing_pose(); }

    rac3::Missiles& missiles() { return m_missiles; }
    rac3::ry3no::Strikes& strikes() { return m_strikes; }

    void use(const orw_service_v1& framework) { m_framework = &framework; }

    // After each game tick.
    void tick() {
        const openrac_play_status status = m_mod.play_status();
        if (status.loads != m_loads) {
            m_missiles.clear();
            m_strikes.clear();
        }
        if (status.phase != OPENRAC_PLAY_PLAYING) return;
        if (status.loads != m_loads) {
            m_loads = status.loads;
            m_props.restart(m_mod);
            m_markers.restart(m_mod);
            m_rays.restart(m_mod);
            log_ryno2();
        }
        // Marked anew each tick the gun is in hand.
        m_markers.draw(m_mod, m_camera, m_marked, m_seconds);
        m_marked.clear();
        tick_strikes();
        if (m_missiles.all().empty()) return;
        m_hero.gun_position(m_gun);  // the last place, once he has put it away
        m_ended.clear();
        m_missiles.tick(m_seconds, m_hero.position(), m_gun, m_world,
                        [this](const rac3::Missile& m, const rac3::Contact& c) { m_ended.push_back({m, c}); },
                        [this](const rac3::Missile& m) { m_props.release(m_mod, m); });
        m_props.draw(m_mod, m_missiles.all());
        if (m_ended.empty()) return;
        const std::vector<rac3::Body> bodies = m_world.bodies();
        for (const End& end : m_ended) {
            for (const rac3::Hit& hit : rac3::hits_of(end.missile, end.contact, bodies)) {
                post(end.missile.warhead.weapon, end.contact.point, hit);
            }
        }
    }

private:
    struct End {
        rac3::Missile missile;
        rac3::Contact contact;
    };

    // The RYNOCIRATOR's strikes and their rays.
    void tick_strikes() {
        rac3::View view;
        // Without a camera only the rays' first directions and the side of the shove differ.
        if (!m_camera.view(view)) view = {m_hero.position(), {1.0f, 0.0f, 0.0f}, {}, {}};
        m_strikes.tick(m_seconds, view.eye, [&](const rac3::ry3no::Strike& s) { strike(s, view); });
        std::vector<rac3::Vec> ways;
        for (const rac3::ry3no::Ray& r : m_strikes.rays()) ways.push_back(r.along);
        // RAC3's 0x204080FF: orange, a quarter strong.
        const float colour[4] = {1.0f, 0.5f, 0.25f, 0.25f};
        m_rays.draw(m_mod, m_strikes.rays_from(), ways, m_strikes.ray_length(), view.eye, colour);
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
            post(s.weapon, c.aim, {c.target.slot, rac3::kSplashHit, s.damage, shove});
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

    // Through the framework, so that the kill is the weapon's even after a switch.
    void post(std::uint32_t weapon, rac3::Vec p, const rac3::Hit& hit) {
        if (m_framework == nullptr) return;
        orw_hit h{};
        h.size = sizeof h;
        h.victim = hit.slot;
        h.attacker = -1;  // the gun in the hero's hands
        h.mask = hit.mask;
        h.damage = hit.damage;
        const rac3::Vec v = hit.direction;
        h.position[0] = p.x, h.position[1] = p.y, h.position[2] = p.z;
        h.velocity[0] = v.x, h.velocity[1] = v.y, h.velocity[2] = v.z;
        if (m_framework->post_hit_ex(weapon, &h) != ORW_E_UNAVAILABLE) return;
        // His hands are empty (or the victim is gone): the hit still lands, as his own.
        h.attacker = m_mod.moby_slot_of(m_hero.body());
        if (h.attacker >= 0) m_framework->post_hit_ex(weapon, &h);
    }

    openrac::Mod& m_mod;
    rac3::Hero m_hero;
    rac3::GameWorld m_world;
    rac3::Camera m_camera;
    const orw_service_v1* m_framework = nullptr;
    StartPose m_start_pose;
    float m_seconds;  // in a game tick
    std::uint32_t m_loads = 0;
    bool m_logged = false;
    rac3::Vec m_gun;
    rac3::Missiles m_missiles;
    std::vector<End> m_ended;  // on something, this tick
    rac3::MissileProps m_props{"assets/missile.glb"};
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
                  "Install Custom Weapon Framework 0.58.0 or later and switch it on.");
        return nullptr;
    }
    if (version != ORW_SERVICE_VERSION || framework->size < sizeof(orw_service_v1)) {
        mod.error("no weapons added: this Custom Weapon Framework offers service version " + std::to_string(version) +
                  " with a table of " + std::to_string(framework->size) + " bytes. This mod needs version " +
                  std::to_string(ORW_SERVICE_VERSION) + " with at least " + std::to_string(sizeof(orw_service_v1)) +
                  " bytes (framework 0.58.0).");
        return nullptr;
    }
    return framework;
}

void add_ry3no(const openrac::Mod& mod, const orw_service_v1& framework) {
    if (!mod.setting<bool>("ry3no_enabled")) {
        mod.info("RY3NO: switched off in the settings. Its saved ammo and XP are kept.");
        return;
    }
    g_play->use(framework);
    const BalanceMode mode = balance_setting(mod, "ry3no_balance");
    std::uint32_t weapon = 0;
    const std::int32_t result = rac3::ry3no::register_weapon(framework, mode, *g_play, g_play->missiles(),
                                                              g_play->strikes(), weapon);
    if (result != ORW_OK) {
        mod.error("RY3NO: the framework refused it (" + std::to_string(result) + "). Its own log line says why.");
        return;
    }
    mod.info("RY3NO: registered as weapon " + std::to_string(weapon) + " with " + name_of(mode) + " balance");
}

void load(openrac::Mod& mod) {
    if (!mod.has_services()) throw openrac::Error("this OpenRAC has no services between mods (interface 1.42)");
    const std::uint32_t hero = rac3::hero_address(mod.version());
    if (hero == 0) throw openrac::Error("unknown Going Commando disc: " + std::string(mod.version()));
    g_play = std::make_unique<Play>(mod, hero);
    mod.on_frame([] { g_play->tick(); });
    mod.on_mods_loaded([&mod] {
        if (const orw_service_v1* framework = find_framework(mod)) add_ry3no(mod, *framework);
    });
}

}  // namespace

OPENRAC_MOD_CPP("rac3-weapons", "0.7.0", load)
