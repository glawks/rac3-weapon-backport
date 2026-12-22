// SPDX-License-Identifier: GPL-3.0-or-later
// Finds the Custom Weapon Framework, registers each weapon that is switched on, and runs what they
// share: the hero's firing pose and the missiles.
#include <cstdint>
#include <memory>
#include <string>

#include "openrac/mod.hpp"

#include "custom-weapon-framework/service.h"
#include "shared/balance_mode.hpp"
#include "shared/hero.hpp"
#include "shared/missile_props.hpp"
#include "shared/missiles.hpp"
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
        : m_mod(mod), m_hero(mod.api().memory, hero), m_start_pose(find_start_pose(mod)),
          m_seconds(mod.version() == "pal" ? 1.0f / 50.0f : 1.0f / 60.0f) {
        if (m_start_pose == nullptr) mod.error("no firing pose: this OpenRAC has no start_equipped_item_animation");
    }

    bool may_fire() override { return m_hero.may_fire(); }

    bool muzzle(rac3::Vec offset, rac3::Vec& from, rac3::Vec& direction) override {
        openrac_camera camera{};
        if (m_hero.in_first_person() && m_mod.camera_view(camera)) {
            // As both games do: a little below and right of the eye, towards a point 30 ahead of it.
            // RAC3 stops that point at the first wall, which needs the collision of Stage 4.
            const auto vec = [](const float(&v)[3]) { return rac3::Vec{v[0], v[1], v[2]}; };
            const rac3::Vec eye = vec(camera.eye), ahead = vec(camera.forward);
            from = eye + vec(camera.up) * -0.2f + vec(camera.left) * -0.25f;
            direction = rac3::unit(eye + ahead * 30.0f - from, ahead);
            return true;
        }
        return m_hero.muzzle(offset, from, direction);
    }

    void start_firing_pose() override {
        if (m_start_pose != nullptr) m_start_pose();
    }
    void hold_firing_pose() override { m_hero.hold_firing_pose(); }

    rac3::Missiles& missiles() { return m_missiles; }

    // After each game tick.
    void tick() {
        const openrac_play_status status = m_mod.play_status();
        if (status.loads != m_loads) m_missiles.clear();
        if (status.phase != OPENRAC_PLAY_PLAYING) return;
        if (status.loads != m_loads) {
            m_loads = status.loads;
            m_props.restart(m_mod);
        }
        if (m_missiles.all().empty()) return;
        m_hero.gun_position(m_gun);  // the last place, once he has put it away
        m_missiles.tick(m_seconds, m_hero.position(), m_gun,
                        [this](const rac3::Missile& m) { m_props.release(m_mod, m); });
        m_props.draw(m_mod, m_missiles.all());
    }

private:
    openrac::Mod& m_mod;
    rac3::Hero m_hero;
    StartPose m_start_pose;
    float m_seconds;  // in a game tick
    std::uint32_t m_loads = 0;
    rac3::Vec m_gun;
    rac3::Missiles m_missiles;
    rac3::MissileProps m_props{"assets/missile.glb"};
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
    const BalanceMode mode = balance_setting(mod, "ry3no_balance");
    std::uint32_t weapon = 0;
    const std::int32_t result = rac3::ry3no::register_weapon(framework, mode, *g_play, g_play->missiles(), weapon);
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

OPENRAC_MOD_CPP("rac3-weapons", "0.3.0", load)
