// SPDX-License-Identifier: GPL-3.0-or-later
// Finds the Custom Weapon Framework, registers each weapon that is switched on, and runs them.
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "openrac/games/rac2.hpp"
#include "openrac/mod.hpp"

#include "custom-weapon-framework/service.h"
#include "shared/balance_mode.hpp"
#include "shared/draw_time.hpp"
#include "shared/hero.hpp"
#include "shared/session.hpp"
#include "shared/weapon.hpp"
#include "weapons/agents_of_doom/play.hpp"
#include "weapons/annihilator/play.hpp"
#include "weapons/disc_blade/play.hpp"
#include "weapons/flux_rifle/play.hpp"
#include "weapons/holo_shield/play.hpp"
#include "weapons/infector/play.hpp"
#include "weapons/n60_storm/play.hpp"
#include "weapons/nitro_launcher/play.hpp"
#include "weapons/plasma_whip/play.hpp"
#include "weapons/qwack_o_ray/play.hpp"
#include "weapons/rift_inducer/play.hpp"
#include "weapons/ry3no/play.hpp"
#include "weapons/shock_blaster/play.hpp"
#include "weapons/spitting_hydra/play.hpp"
#include "weapons/suck_cannon/play.hpp"

namespace {

using rac3::BalanceMode;

constexpr const char* kModId = "rac3-weapons";

// The game, and the weapons that are switched on.
class Mod {
public:
    Mod(openrac::Mod& mod, std::uint32_t hero)
        : m_session(mod, hero), m_draw_time(
              mod, [this] { return std::any_of(m_weapons.begin(), m_weapons.end(), [](const auto& w) { return w->drawing(); }); },
              [this] {
                  for (const auto& w : m_weapons) w->draw();
              }) {}

    void add_weapons(const orw_service_v1& framework) {
        m_session.framework = &framework;
        add<rac3::ry3no::Play>("RY3NO", "ry3no", [this](rac3::ry3no::Play& weapon, BalanceMode mode) {
            return weapon.add(mode, ry3no_assets());
        });
        add<rac3::rift_inducer::Play>("Rift Inducer", "rift_inducer", [this](rac3::rift_inducer::Play& weapon, BalanceMode mode) {
            return weapon.add(mode, rift_inducer_assets());
        });
        add<rac3::disc_blade::Play>("Disc Blade Gun", "disc_blade", [this](rac3::disc_blade::Play& weapon, BalanceMode mode) {
            return weapon.add(mode, disc_blade_assets());
        });
        add<rac3::annihilator::Play>("Annihilator", "annihilator", [this](rac3::annihilator::Play& weapon, BalanceMode mode) {
            return weapon.add(mode, annihilator_assets());
        });
        add<rac3::nitro_launcher::Play>("Nitro Launcher", "nitro_launcher", [this](rac3::nitro_launcher::Play& weapon, BalanceMode mode) {
            return weapon.add(mode, nitro_launcher_assets());
        });
        add<rac3::spitting_hydra::Play>("Spitting Hydra", "spitting_hydra", [this](rac3::spitting_hydra::Play& weapon, BalanceMode mode) {
            return weapon.add(mode, spitting_hydra_assets());
        });
        add<rac3::shock_blaster::Play>("Shock Blaster", "shock_blaster", [this](rac3::shock_blaster::Play& weapon, BalanceMode mode) {
            return weapon.add(mode, shock_blaster_assets());
        });
        add<rac3::n60_storm::Play>("N60 Storm", "n60_storm", [this](rac3::n60_storm::Play& weapon, BalanceMode mode) {
            return weapon.add(mode, n60_storm_assets());
        });
        add<rac3::infector::Play>("Infector", "infector", [this](rac3::infector::Play& weapon, BalanceMode mode) {
            return weapon.add(mode, infector_assets());
        });
        add<rac3::plasma_whip::Play>("Plasma Whip", "plasma_whip", [this](rac3::plasma_whip::Play& weapon, BalanceMode mode) {
            return weapon.add(mode, plasma_whip_assets());
        });
        add<rac3::suck_cannon::Play>("Suck Cannon", "suck_cannon", [this](rac3::suck_cannon::Play& weapon, BalanceMode mode) {
            return weapon.add(mode, suck_cannon_assets());
        });
        add<rac3::agents_of_doom::Play>("Agents of Doom", "agents_of_doom", [this](rac3::agents_of_doom::Play& weapon, BalanceMode mode) {
            return weapon.add(mode, agents_of_doom_assets());
        });
        add<rac3::flux_rifle::Play>("Flux Rifle", "flux_rifle", [this](rac3::flux_rifle::Play& weapon, BalanceMode mode) {
            return weapon.add(mode, flux_rifle_assets());
        });
        add<rac3::holo_shield::Play>("Holo Shield Glove", "holo_shield", [this](rac3::holo_shield::Play& weapon, BalanceMode mode) {
            return weapon.add(mode, holo_shield_assets());
        });
        add<rac3::qwack_o_ray::Play>("Qwack-O-Ray", "qwack_o_ray", [this](rac3::qwack_o_ray::Play& weapon, BalanceMode mode) {
            return weapon.add(mode, qwack_o_ray_assets());
        });
    }

    // After each game tick.
    void tick() {
        const openrac_play_status status = m_session.mod.play_status();
        const bool new_level = status.loads != m_session.loads;
        // A menu lies over the level as it was, so its effects stay too.
        const bool playing = status.phase == OPENRAC_PLAY_PLAYING;
        m_draw_time.allow(playing || (!new_level && status.phase == OPENRAC_PLAY_MENU));
        if (new_level) {
            for (const auto& w : m_weapons) w->leave_level();
            m_session.enemies.clear();
            m_session.rumble.stop();
        }
        if (!playing) {
            for (const auto& w : m_weapons) w->idle();
            m_session.rumble.stop();
            m_session.tick_rumble();
            return;
        }
        if (new_level) {
            m_session.loads = status.loads;
            m_draw_time.enter_level();
            for (const auto& w : m_weapons) w->enter_level();
        }
        m_session.look();
        for (const auto& w : m_weapons) w->tick();
        m_session.tick_rumble();
    }

    rac3::Gate& gate() { return m_session.gate; }
    void buttons(std::uint32_t held) { m_session.buttons = held; }

    // Comes twice a frame where OpenRAC can draw under the HUD.
    void draw_over(const openrac_overlay& overlay) const {
        const bool top = openrac::overlay_layer(&overlay) == OPENRAC_OVERLAY_LAYER_TOP;
        if (!top || !m_under_hud) {
            for (const auto& w : m_weapons) w->draw_under_hud(overlay);
        }
        if (top) {
            for (const auto& w : m_weapons) w->draw_over(overlay);
        }
    }
    void under_hud(bool can) { m_under_hud = can; }

private:
    // `key` starts the names of its settings. `register_with` returns the framework's ORW_OK or ORW_E_*.
    template <class Weapon, class Register>
    void add(const std::string& name, const std::string& key, Register register_with) {
        const openrac::Mod& mod = m_session.mod;
        if (!mod.setting<bool>((key + "_enabled").c_str())) {
            mod.info(name + ": switched off in the settings. Its saved ammo and XP are kept.");
            return;
        }
        const bool rac3_mode = mod.setting<std::string>((key + "_balance").c_str()) == "rac3";
        auto weapon = std::make_unique<Weapon>(m_session);
        const std::int32_t result = register_with(*weapon, rac3_mode ? BalanceMode::Rac3 : BalanceMode::Rac2);
        if (result != ORW_OK) {
            mod.error(name + ": the framework refused it (" + std::to_string(result) + "). Its own log line says why.");
            return;
        }
        m_weapons.push_back(std::move(weapon));
        mod.info(name + ": registered with " + (rac3_mode ? "RAC3" : "RAC2") + " balance");
    }

    // Where RAC3's own data and this mod's folder are. False, with the reason in the log, for a player
    // without that game: the weapon has this mod's own looks and sounds then.
    bool find_rac3(const std::string& weapon, std::filesystem::path& data, std::filesystem::path& folder) const {
        namespace fs = std::filesystem;
        const openrac::Mod& mod = m_session.mod;
        std::string place;
        const int found = mod.game_data_dir("rac3", place);
        folder = fs::u8path(mod.plugins_folder()) / kModId;
        data = fs::u8path(place);
        std::error_code ignored;
        if (found > 0 && fs::exists(folder / "openrac-mod.json", ignored)) return true;
        mod.info(weapon + (found == 0  ? ": Ratchet & Clank 3 is not installed in OpenRAC, so this mod's own looks and sounds are used"
                           : found < 0 ? ": this OpenRAC cannot say where Ratchet & Clank 3's data is, so this mod's own looks are used"
                                       : ": cannot find this mod's own folder, so its own looks and sounds are used"));
        return false;
    }

    rac3::ry3no::Assets ry3no_assets() const {
        std::filesystem::path data, folder;
        if (!find_rac3("RY3NO", data, folder)) return rac3::ry3no::own_assets();
        return rac3::ry3no::rac3_assets(data, folder, [this](const std::string& line) { m_session.mod.info(line); });
    }

    rac3::rift_inducer::Assets rift_inducer_assets() const {
        std::filesystem::path data, folder;
        if (!find_rac3("Rift Inducer", data, folder)) return rac3::rift_inducer::own_assets();
        return rac3::rift_inducer::rac3_assets(data, folder, [this](const std::string& line) { m_session.mod.info(line); });
    }

    rac3::disc_blade::Assets disc_blade_assets() const {
        std::filesystem::path data, folder;
        if (!find_rac3("Disc Blade Gun", data, folder)) return rac3::disc_blade::own_assets();
        return rac3::disc_blade::rac3_assets(data, folder, [this](const std::string& line) { m_session.mod.info(line); });
    }

    rac3::annihilator::Assets annihilator_assets() const {
        std::filesystem::path data, folder;
        if (!find_rac3("Annihilator", data, folder)) return rac3::annihilator::own_assets();
        return rac3::annihilator::rac3_assets(data, folder, [this](const std::string& line) { m_session.mod.info(line); });
    }

    rac3::nitro_launcher::Assets nitro_launcher_assets() const {
        std::filesystem::path data, folder;
        if (!find_rac3("Nitro Launcher", data, folder)) return rac3::nitro_launcher::own_assets();
        return rac3::nitro_launcher::rac3_assets(data, folder, [this](const std::string& line) { m_session.mod.info(line); });
    }

    rac3::spitting_hydra::Assets spitting_hydra_assets() const {
        std::filesystem::path data, folder;
        if (!find_rac3("Spitting Hydra", data, folder)) return rac3::spitting_hydra::own_assets();
        return rac3::spitting_hydra::rac3_assets(data, folder, [this](const std::string& line) { m_session.mod.info(line); });
    }

    rac3::shock_blaster::Assets shock_blaster_assets() const {
        std::filesystem::path data, folder;
        if (!find_rac3("Shock Blaster", data, folder)) return rac3::shock_blaster::own_assets();
        return rac3::shock_blaster::rac3_assets(data, folder, [this](const std::string& line) { m_session.mod.info(line); });
    }

    rac3::n60_storm::Assets n60_storm_assets() const {
        std::filesystem::path data, folder;
        if (!find_rac3("N60 Storm", data, folder)) return rac3::n60_storm::own_assets();
        return rac3::n60_storm::rac3_assets(data, folder, [this](const std::string& line) { m_session.mod.info(line); });
    }

    rac3::infector::Assets infector_assets() const {
        std::filesystem::path data, folder;
        if (!find_rac3("Infector", data, folder)) return rac3::infector::own_assets();
        return rac3::infector::rac3_assets(data, folder, [this](const std::string& line) { m_session.mod.info(line); });
    }

    rac3::plasma_whip::Assets plasma_whip_assets() const {
        std::filesystem::path data, folder;
        if (!find_rac3("Plasma Whip", data, folder)) return rac3::plasma_whip::own_assets();
        return rac3::plasma_whip::rac3_assets(data, folder, [this](const std::string& line) { m_session.mod.info(line); });
    }

    rac3::suck_cannon::Assets suck_cannon_assets() const {
        std::filesystem::path data, folder;
        if (!find_rac3("Suck Cannon", data, folder)) return rac3::suck_cannon::own_assets();
        return rac3::suck_cannon::rac3_assets(data, folder, [this](const std::string& line) { m_session.mod.info(line); });
    }

    rac3::agents_of_doom::Assets agents_of_doom_assets() const {
        std::filesystem::path data, folder;
        if (!find_rac3("Agents of Doom", data, folder)) return rac3::agents_of_doom::own_assets();
        return rac3::agents_of_doom::rac3_assets(data, folder, [this](const std::string& line) { m_session.mod.info(line); });
    }

    rac3::flux_rifle::Assets flux_rifle_assets() const {
        std::filesystem::path data, folder;
        if (!find_rac3("Flux Rifle", data, folder)) return rac3::flux_rifle::own_assets();
        return rac3::flux_rifle::rac3_assets(data, folder, [this](const std::string& line) { m_session.mod.info(line); });
    }

    rac3::holo_shield::Assets holo_shield_assets() const {
        std::filesystem::path data, folder;
        if (!find_rac3("Holo Shield Glove", data, folder)) return rac3::holo_shield::own_assets();
        return rac3::holo_shield::rac3_assets(data, folder, [this](const std::string& line) { m_session.mod.info(line); });
    }

    rac3::qwack_o_ray::Assets qwack_o_ray_assets() const {
        std::filesystem::path data, folder;
        if (!find_rac3("Qwack-O-Ray", data, folder)) return rac3::qwack_o_ray::own_assets();
        return rac3::qwack_o_ray::rac3_assets(data, folder, [this](const std::string& line) { m_session.mod.info(line); });
    }

    rac3::Session m_session;
    std::vector<std::unique_ptr<rac3::Weapon>> m_weapons;
    rac3::DrawTime m_draw_time;
    bool m_under_hud = false;
};
std::unique_ptr<Mod> g_mod;

// Framework 0.61.0's table, the oldest this mod runs on: all it calls is in there. The table of the service.h it
// is built with is longer, so its size must not be asked for.
constexpr std::size_t kTableBytes = offsetof(orw_service_v1, level_info);

// The framework's table, or null (with the reason in the log) when this mod cannot use it.
const orw_service_v1* find_framework(const openrac::Mod& mod) {
    std::uint32_t version = 0;
    const auto* framework = mod.service<orw_service_v1>(ORW_SERVICE_NAME, ORW_SERVICE_VERSION, &version);
    if (framework == nullptr) {
        mod.error("no weapons added: the Custom Weapon Framework's service was not found. "
                  "Install Custom Weapon Framework 0.61.0 or later and switch it on.");
        return nullptr;
    }
    if (version != ORW_SERVICE_VERSION || framework->size < kTableBytes) {
        mod.error("no weapons added: this Custom Weapon Framework offers service version " + std::to_string(version) +
                  " with a table of " + std::to_string(framework->size) + " bytes. This mod needs version " +
                  std::to_string(ORW_SERVICE_VERSION) + " with at least " + std::to_string(kTableBytes) +
                  " bytes (framework 0.61.0).");
        return nullptr;
    }
    return framework;
}

// The Infector's infected enemies and the Holo Shield Glove's shields need both. OpenRAC gives them out while a mod is loaded only, the first to one mod alone.
void take_gate(openrac::Mod& mod) {
    if (!mod.setting<bool>("infector_enabled") && !mod.setting<bool>("holo_shield_enabled")) return;
    try {
        mod.on_moby_update([](void*, int slot, int phase) -> int {
            if (phase == OPENRAC_MOBY_BEFORE) {
                g_mod->gate().before_update(slot);
            } else {
                g_mod->gate().after_update(slot);
            }
            return 0;
        });
        g_mod->gate().updates = true;
        mod.hook<openrac::rac2::Moby_PostHit>([](auto original, std::uint32_t victim, std::uint32_t request) {
            if (!g_mod->gate().hit(victim, request)) original(victim, request);
        });
        g_mod->gate().hits = true;
    } catch (const openrac::Error& e) {
        mod.info(std::string("no calls around the enemies' updates: ") + e.what());
    }
}

// The Plasma Whip is thrown with R1 held, and R1 and R2 zoom the Flux Rifle's scope. Nothing is changed in what the game reads.
void take_buttons(openrac::Mod& mod) {
    if (!mod.setting<bool>("plasma_whip_enabled") && !mod.setting<bool>("flux_rifle_enabled")) return;
    try {
        mod.on_pad([](int port, std::uint8_t* report, int size) {
            // A bit is clear while its button is held.
            if (port == 0 && size >= 2) g_mod->buttons(~static_cast<std::uint32_t>(report[0] | report[1] << 8) & 0xFFFF);
        });
    } catch (const openrac::Error& e) {
        mod.error(std::string("the Plasma Whip can only be thrown in first person, and the Flux Rifle's scope does not zoom: ") + e.what());
    }
}

void load(openrac::Mod& mod) {
    if (!mod.has_services()) throw openrac::Error("this OpenRAC has no services between mods (interface 1.42)");
    const std::uint32_t hero = rac3::hero_address(mod.version());
    if (hero == 0) throw openrac::Error("unknown Going Commando disc: " + std::string(mod.version()));
    g_mod = std::make_unique<Mod>(mod, hero);
    mod.on_frame([] { g_mod->tick(); });
    take_gate(mod);
    take_buttons(mod);
    // Has OpenRAC's menu show the player's rumble settings for it.
    if (!mod.set_motors(0, 0, 0)) mod.info("no rumble: this OpenRAC has no controller motors for mods here");
    const auto draw_over = [](void*, const openrac_overlay* overlay) { g_mod->draw_over(*overlay); };
    const bool under_hud = mod.on_overlay_phases(draw_over, nullptr, OPENRAC_OVERLAY_PLAYING | OPENRAC_OVERLAY_UNDER_HUD);
    g_mod->under_hud(under_hud);
    if (!under_hud && !mod.on_overlay(draw_over)) {
        mod.error("the white flashes of the big blasts will be missing: this OpenRAC draws nothing over the level");
    }
    mod.on_mods_loaded([&mod] {
        if (const orw_service_v1* framework = find_framework(mod)) g_mod->add_weapons(*framework);
    });
}

}  // namespace

OPENRAC_MOD_CPP("rac3-weapons", "0.35.0", load)
