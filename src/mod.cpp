// SPDX-License-Identifier: GPL-3.0-or-later
// Finds the Custom Weapon Framework and registers each weapon that is switched on.
#include <cstdint>
#include <string>

#include "openrac/mod.hpp"

#include "custom-weapon-framework/service.h"
#include "shared/balance_mode.hpp"
#include "weapons/ry3no/ry3no.hpp"

namespace {

using rac3::BalanceMode;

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
    const std::int32_t result = rac3::ry3no::register_weapon(framework, mode, weapon);
    if (result != ORW_OK) {
        mod.error("RY3NO: the framework refused it (" + std::to_string(result) + "). Its own log line says why.");
        return;
    }
    mod.info("RY3NO: registered as weapon " + std::to_string(weapon) + " with " + name_of(mode) + " balance");
}

void load(openrac::Mod& mod) {
    if (!mod.has_services()) throw openrac::Error("this OpenRAC has no services between mods (interface 1.42)");
    mod.on_mods_loaded([&mod] {
        if (const orw_service_v1* framework = find_framework(mod)) add_ry3no(mod, *framework);
    });
}

}  // namespace

OPENRAC_MOD_CPP("rac3-weapons", "0.1.0", load)
