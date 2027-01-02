// SPDX-License-Identifier: GPL-3.0-or-later
// The weapons in the framework's own registry: levels, caps, saves, both modes, switched off and on,
// each by itself and both together.
// Built only with -DORW_FRAMEWORK_DIR. The copy below follows svc_register in its src/mod/main.cpp.
#include "check.hpp"

#include <vector>

#include "core/registry.hpp"
#if __has_include("core/page_groups.hpp")  // framework 0.68.0
#include "core/page_groups.hpp"
#define HAS_PAGE_GROUPS
#endif
#include "weapons/annihilator/annihilator.hpp"
#include "weapons/disc_blade/disc_blade.hpp"
#include "weapons/infector/infector.hpp"
#include "weapons/plasma_whip/plasma_whip.hpp"
#include "weapons/qwack_o_ray/qwack_o_ray.hpp"
#include "weapons/suck_cannon/suck_cannon.hpp"
#include "weapons/agents_of_doom/agents_of_doom.hpp"
#include "weapons/flux_rifle/flux_rifle.hpp"
#include "weapons/holo_shield/holo_shield.hpp"
#include "weapons/n60_storm/n60_storm.hpp"
#include "weapons/nitro_launcher/nitro_launcher.hpp"
#include "weapons/rift_inducer/rift_inducer.hpp"
#include "weapons/ry3no/ry3no.hpp"
#include "weapons/shock_blaster/shock_blaster.hpp"
#include "weapons/spitting_hydra/spitting_hydra.hpp"

#include "backend/rac2/proxy_backend.hpp"

using rac3::BalanceMode;
using Save = std::vector<std::uint8_t>;

namespace {

const rac3::ry3no::Assets kAssets;  // the description points into it
const rac3::rift_inducer::Assets kRiftAssets = rac3::rift_inducer::own_assets();

orw::Handle add(orw::Registry& registry, const orw_weapon_desc& d) {
    orw::WeaponDef def;
    // The framework (service register_weapon) refuses a weapon with any other look.
    CHECK(orw::rac2::ProxyBackend::valid_presentation(d.look));
    def.id = d.id;
    def.name = d.name;
    def.description = d.description;
    def.presentation = d.look;
    def.max_ammo = d.max_ammo;
    def.starting_ammo = d.starting_ammo;
    def.cooldown_seconds = d.cooldown_seconds;
    def.flags = orw::kFlagCustomFire | orw::kFlagDryFire;
    def.level_xp.assign(d.level_xp, d.level_xp + d.level_count - 1);
    def.level_max_ammo.assign(d.level_max_ammo, d.level_max_ammo + d.level_count);
    def.xp_scale = 1.0f;
    def.pickup_ammo = d.pickup_ammo;
    def.price = d.price;
    def.ammo_price = d.ammo_price;
    def.vendor_planet = d.vendor_planet;
#ifdef HAS_PAGE_GROUPS
    CHECK(d.page_group != nullptr && orw::valid_page_group(d.page_group));
    def.page_group = d.page_group;
#endif
    for (std::uint32_t i = 0; i < d.level_count; ++i) def.level_name.push_back(d.level_name[i] != nullptr ? d.level_name[i] : "");
    orw::Handle h = orw::kNoWeapon;
    CHECK(registry.register_weapon(d.owner, def, &h) == orw::Result::Ok);
    return h;
}
orw::Handle add(orw::Registry& registry, BalanceMode mode) { return add(registry, rac3::ry3no::describe(mode, kAssets)); }
orw::Handle add_rift(orw::Registry& registry, BalanceMode mode) { return add(registry, rac3::rift_inducer::describe(mode, kRiftAssets)); }

// The Rift Inducer's levels, and beside the RY3NO: each has its own ammo, XP and level, in one save.
// The Disc Blade Gun, on its own and beside another weapon.
void check_disc_blade() {
    static const rac3::disc_blade::Assets assets = rac3::disc_blade::own_assets();
    for (const BalanceMode mode : {BalanceMode::Rac2, BalanceMode::Rac3}) {
        orw::Registry registry;
        const orw::Handle rift = add_rift(registry, mode), h = add(registry, rac3::disc_blade::describe(mode, assets));
        CHECK(h != 0 && h != rift && registry.grant(h) == orw::Result::Ok && registry.grant(rift) == orw::Result::Ok);
        CHECK(registry.fire(h) == orw::Result::Ok && registry.state(h)->ammo == 24 && registry.state(rift)->ammo == 8);
        const auto& points = rac3::disc_blade::balance(mode).xp_points;
        for (std::size_t i = 0; i < points.size(); ++i) {
            registry.add_xp(h, points[i] * rac3::kXpUnitsPerPoint - registry.state(h)->xp);
            CHECK(registry.state(h)->level == i + 2 && registry.state(rift)->level == 1);
        }
    }
}

// The Spitting Hydra, on its own and beside another weapon.
void check_spitting_hydra() {
    static const rac3::spitting_hydra::Assets assets = rac3::spitting_hydra::own_assets();
    for (const BalanceMode mode : {BalanceMode::Rac2, BalanceMode::Rac3}) {
        orw::Registry registry;
        const orw::Handle rift = add_rift(registry, mode), h = add(registry, rac3::spitting_hydra::describe(mode, assets));
        CHECK(h != 0 && h != rift && registry.grant(h) == orw::Result::Ok && registry.grant(rift) == orw::Result::Ok);
        CHECK(registry.fire(h) == orw::Result::Ok && registry.state(h)->ammo == 14 && registry.state(rift)->ammo == 8);
        const auto& points = rac3::spitting_hydra::balance(mode).xp_points;
        for (std::size_t i = 0; i < points.size(); ++i) {
            registry.add_xp(h, points[i] * rac3::kXpUnitsPerPoint - registry.state(h)->xp);
            CHECK(registry.state(h)->level == i + 2 && registry.state(rift)->level == 1);
        }
    }
}

// The Shock Blaster, on its own and beside another weapon. The Cannon's beam takes ten rounds in one tick.
void check_shock_blaster() {
    static const rac3::shock_blaster::Assets assets = rac3::shock_blaster::own_assets();
    for (const BalanceMode mode : {BalanceMode::Rac2, BalanceMode::Rac3}) {
        orw::Registry registry;
        const orw::Handle rift = add_rift(registry, mode), h = add(registry, rac3::shock_blaster::describe(mode, assets));
        CHECK(h != 0 && h != rift && registry.grant(h) == orw::Result::Ok && registry.grant(rift) == orw::Result::Ok);
        for (int i = 0; i < 10; ++i) CHECK(registry.fire(h) == orw::Result::Ok);
        CHECK(registry.state(h)->ammo == 20 && registry.state(rift)->ammo == 8);
        const auto& points = rac3::shock_blaster::balance(mode).xp_points;
        for (std::size_t i = 0; i < points.size(); ++i) {
            registry.add_xp(h, points[i] * rac3::kXpUnitsPerPoint - registry.state(h)->xp);
            CHECK(registry.state(h)->level == i + 2 && registry.state(rift)->level == 1);
        }
        CHECK(registry.max_ammo(h) == 50);
    }
}

// The N60 Storm, on its own and beside another weapon.
void check_n60_storm() {
    static const rac3::n60_storm::Assets assets = rac3::n60_storm::own_assets();
    for (const BalanceMode mode : {BalanceMode::Rac2, BalanceMode::Rac3}) {
        orw::Registry registry;
        const orw::Handle rift = add_rift(registry, mode), h = add(registry, rac3::n60_storm::describe(mode, assets));
        CHECK(h != 0 && h != rift && registry.grant(h) == orw::Result::Ok && registry.grant(rift) == orw::Result::Ok);
        for (int i = 0; i < 10; ++i) CHECK(registry.fire(h) == orw::Result::Ok);
        CHECK(registry.state(h)->ammo == 140 && registry.state(rift)->ammo == 8);
        const auto& points = rac3::n60_storm::balance(mode).xp_points;
        for (std::size_t i = 0; i < points.size(); ++i) {
            registry.add_xp(h, points[i] * rac3::kXpUnitsPerPoint - registry.state(h)->xp);
            CHECK(registry.state(h)->level == i + 2 && registry.state(rift)->level == 1);
        }
        CHECK(registry.max_ammo(h) == 300);
    }
}

// The Infector, on its own and beside another weapon.
void check_infector() {
    static const rac3::infector::Assets assets = rac3::infector::own_assets();
    for (const BalanceMode mode : {BalanceMode::Rac2, BalanceMode::Rac3}) {
        orw::Registry registry;
        const orw::Handle rift = add_rift(registry, mode), h = add(registry, rac3::infector::describe(mode, assets));
        CHECK(h != 0 && h != rift && registry.grant(h) == orw::Result::Ok && registry.grant(rift) == orw::Result::Ok);
        for (int i = 0; i < 10; ++i) CHECK(registry.fire(h) == orw::Result::Ok);
        CHECK(registry.state(h)->ammo == 5 && registry.state(rift)->ammo == 8);
        const auto& points = rac3::infector::balance(mode).xp_points;
        for (std::size_t i = 0; i < points.size(); ++i) {
            registry.add_xp(h, points[i] * rac3::kXpUnitsPerPoint - registry.state(h)->xp);
            CHECK(registry.state(h)->level == i + 2 && registry.state(rift)->level == 1);
        }
        CHECK(registry.max_ammo(h) == 20);
    }
}

// The Plasma Whip, on its own and beside another weapon.
void check_plasma_whip() {
    static const rac3::plasma_whip::Assets assets = rac3::plasma_whip::own_assets();
    for (const BalanceMode mode : {BalanceMode::Rac2, BalanceMode::Rac3}) {
        orw::Registry registry;
        const orw::Handle rift = add_rift(registry, mode), h = add(registry, rac3::plasma_whip::describe(mode, assets));
        CHECK(h != 0 && h != rift && registry.grant(h) == orw::Result::Ok && registry.grant(rift) == orw::Result::Ok);
        for (int i = 0; i < 10; ++i) CHECK(registry.fire(h) == orw::Result::Ok);
        CHECK(registry.state(h)->ammo == 15 && registry.state(rift)->ammo == 8);
        const auto& points = rac3::plasma_whip::balance(mode).xp_points;
        for (std::size_t i = 0; i < points.size(); ++i) {
            registry.add_xp(h, points[i] * rac3::kXpUnitsPerPoint - registry.state(h)->xp);
            CHECK(registry.state(h)->level == i + 2 && registry.state(rift)->level == 1);
        }
        CHECK(registry.max_ammo(h) == 50);
        // Its handle leaves the hand while it is thrown.
        const float nowhere[3] = {};
        CHECK(registry.set_model_placement(h, 0.001f, nowhere, nowhere) == orw::Result::Ok && registry.set_model_placement(h, 1.0f, nowhere, nowhere) == orw::Result::Ok);
    }
}

// The Suck Cannon starts empty, and its ammo is what the mod adds.
void check_suck_cannon() {
    static const rac3::suck_cannon::Assets assets = rac3::suck_cannon::own_assets();
    for (const BalanceMode mode : {BalanceMode::Rac2, BalanceMode::Rac3}) {
        orw::Registry registry;
        const orw::Handle rift = add_rift(registry, mode), h = add(registry, rac3::suck_cannon::describe(mode, assets));
        CHECK(h != 0 && h != rift && registry.grant(h) == orw::Result::Ok && registry.grant(rift) == orw::Result::Ok);
        CHECK(registry.state(h)->ammo == 0 && registry.fire(h) != orw::Result::Ok);
        for (int i = 0; i < 12; ++i) registry.add_ammo(h, 1);
        CHECK(registry.state(h)->ammo == 10 && registry.fire(h) == orw::Result::Ok && registry.state(h)->ammo == 9);
        registry.add_ammo(h, -9);
        CHECK(registry.state(h)->ammo == 0 && registry.state(rift)->ammo == 8);
        const auto& points = rac3::suck_cannon::balance(mode).xp_points;
        for (std::size_t i = 0; i < points.size(); ++i) {
            registry.add_xp(h, points[i] * rac3::kXpUnitsPerPoint - registry.state(h)->xp);
            CHECK(registry.state(h)->level == i + 2 && registry.state(rift)->level == 1);
        }
        CHECK(registry.max_ammo(h) == 20);
    }
}

// The Agents of Doom, which hold two more from V3 on.
void check_agents_of_doom() {
    static const rac3::agents_of_doom::Assets assets = rac3::agents_of_doom::own_assets();
    for (const BalanceMode mode : {BalanceMode::Rac2, BalanceMode::Rac3}) {
        orw::Registry registry;
        const orw::Handle rift = add_rift(registry, mode), h = add(registry, rac3::agents_of_doom::describe(mode, assets));
        CHECK(h != 0 && h != rift && registry.grant(h) == orw::Result::Ok && registry.grant(rift) == orw::Result::Ok);
        CHECK(registry.fire(h) == orw::Result::Ok && registry.state(h)->ammo == 5 && registry.state(rift)->ammo == 8);
        const auto& points = rac3::agents_of_doom::balance(mode).xp_points;
        for (std::size_t i = 0; i < points.size(); ++i) {
            registry.add_xp(h, points[i] * rac3::kXpUnitsPerPoint - registry.state(h)->xp);
            CHECK(registry.state(h)->level == i + 2 && registry.state(rift)->level == 1);
        }
        CHECK(registry.max_ammo(h) == 8);
    }
}

// The Flux Rifle, which holds more at V2 and at V5.
void check_flux_rifle() {
    static const rac3::flux_rifle::Assets assets = rac3::flux_rifle::own_assets();
    for (const BalanceMode mode : {BalanceMode::Rac2, BalanceMode::Rac3}) {
        orw::Registry registry;
        const orw::Handle rift = add_rift(registry, mode), h = add(registry, rac3::flux_rifle::describe(mode, assets));
        CHECK(h != 0 && h != rift && registry.grant(h) == orw::Result::Ok && registry.grant(rift) == orw::Result::Ok);
        CHECK(registry.fire(h) == orw::Result::Ok && registry.state(h)->ammo == 9 && registry.state(rift)->ammo == 8);
        const auto& points = rac3::flux_rifle::balance(mode).xp_points;
        for (std::size_t i = 0; i < points.size(); ++i) {
            registry.add_xp(h, points[i] * rac3::kXpUnitsPerPoint - registry.state(h)->xp);
            CHECK(registry.state(h)->level == i + 2 && registry.state(rift)->level == 1);
        }
        CHECK(registry.max_ammo(h) == 15);
    }
}

// The Holo Shield Glove, which holds more at V3 and at V5.
void check_holo_shield() {
    static const rac3::holo_shield::Assets assets = rac3::holo_shield::own_assets();
    for (const BalanceMode mode : {BalanceMode::Rac2, BalanceMode::Rac3}) {
        orw::Registry registry;
        const orw::Handle rift = add_rift(registry, mode), h = add(registry, rac3::holo_shield::describe(mode, assets));
        CHECK(h != 0 && h != rift && registry.grant(h) == orw::Result::Ok && registry.grant(rift) == orw::Result::Ok);
        CHECK(registry.fire(h) == orw::Result::Ok && registry.state(h)->ammo == 7 && registry.state(rift)->ammo == 8);
        const auto& points = rac3::holo_shield::balance(mode).xp_points;
        for (std::size_t i = 0; i < points.size(); ++i) {
            registry.add_xp(h, points[i] * rac3::kXpUnitsPerPoint - registry.state(h)->xp);
            CHECK(registry.state(h)->level == i + 2 && registry.state(rift)->level == 1);
        }
        CHECK(registry.max_ammo(h) == 12);
    }
}

// The Qwack-O-Ray, which needs no ammo: one round that is never used.
void check_qwack_o_ray() {
    static const rac3::qwack_o_ray::Assets assets = rac3::qwack_o_ray::own_assets();
    for (const BalanceMode mode : {BalanceMode::Rac2, BalanceMode::Rac3}) {
        orw::Registry registry;
        const orw::Handle rift = add_rift(registry, mode), h = add(registry, rac3::qwack_o_ray::describe(mode, assets));
        CHECK(h != 0 && h != rift && registry.grant(h) == orw::Result::Ok && registry.grant(rift) == orw::Result::Ok);
        CHECK(registry.state(h)->ammo == 1 && registry.state(rift)->ammo > 1);
        const auto& points = rac3::qwack_o_ray::balance(mode).xp_points;
        for (std::size_t i = 0; i < points.size(); ++i) {
            registry.add_xp(h, points[i] * rac3::kXpUnitsPerPoint - registry.state(h)->xp);
            CHECK(registry.state(h)->level == i + 2 && registry.state(rift)->level == 1 && registry.max_ammo(h) == 1 && registry.state(h)->ammo == 1);
        }
    }
}

// The Annihilator, on its own and beside another weapon.
void check_annihilator() {
    static const rac3::annihilator::Assets assets = rac3::annihilator::own_assets();
    for (const BalanceMode mode : {BalanceMode::Rac2, BalanceMode::Rac3}) {
        orw::Registry registry;
        const orw::Handle rift = add_rift(registry, mode), h = add(registry, rac3::annihilator::describe(mode, assets));
        CHECK(h != 0 && h != rift && registry.grant(h) == orw::Result::Ok && registry.grant(rift) == orw::Result::Ok);
        CHECK(registry.fire(h) == orw::Result::Ok && registry.state(h)->ammo == 19 && registry.state(rift)->ammo == 8);
        const auto& points = rac3::annihilator::balance(mode).xp_points;
        for (std::size_t i = 0; i < points.size(); ++i) {
            registry.add_xp(h, points[i] * rac3::kXpUnitsPerPoint - registry.state(h)->xp);
            CHECK(registry.state(h)->level == i + 2 && registry.state(rift)->level == 1);
        }
    }
}

// The Nitro Launcher, on its own and beside another weapon.
void check_nitro_launcher() {
    static const rac3::nitro_launcher::Assets assets = rac3::nitro_launcher::own_assets();
    for (const BalanceMode mode : {BalanceMode::Rac2, BalanceMode::Rac3}) {
        orw::Registry registry;
        const orw::Handle rift = add_rift(registry, mode), h = add(registry, rac3::nitro_launcher::describe(mode, assets));
        CHECK(h != 0 && h != rift && registry.grant(h) == orw::Result::Ok && registry.grant(rift) == orw::Result::Ok);
        CHECK(registry.fire(h) == orw::Result::Ok && registry.state(h)->ammo == 7 && registry.state(rift)->ammo == 8);
        const auto& points = rac3::nitro_launcher::balance(mode).xp_points;
        for (std::size_t i = 0; i < points.size(); ++i) {
            registry.add_xp(h, points[i] * rac3::kXpUnitsPerPoint - registry.state(h)->xp);
            CHECK(registry.state(h)->level == i + 2 && registry.state(rift)->level == 1);
        }
    }
}

void check_rift_inducer() {
    for (const BalanceMode mode : {BalanceMode::Rac2, BalanceMode::Rac3}) {
        orw::Registry registry;
        const orw::Handle h = add_rift(registry, mode);
        CHECK(registry.grant(h) == orw::Result::Ok);
        const std::int32_t caps[] = {8, 8, 10, 10, 12};
        CHECK(registry.state(h)->ammo == 8 && registry.max_ammo(h) == 8 && registry.name(h) == "Rift Inducer");
        const rac3::rift_inducer::Balance& b = rac3::rift_inducer::balance(mode);
        std::uint32_t total = 0;
        for (std::size_t i = 0; i < b.xp_points.size(); ++i) {
            registry.add_xp(h, b.xp_points[i] * rac3::kXpUnitsPerPoint - total);
            total = b.xp_points[i] * rac3::kXpUnitsPerPoint;
            CHECK(registry.state(h)->level == i + 2 && registry.max_ammo(h) == caps[i + 1]);
            CHECK(registry.name(h) == (i == 3 ? "Rift Ripper" : "Rift Inducer"));
        }
    }

    orw::Registry both;
    const orw::Handle ry3no = add(both, BalanceMode::Rac3), rift = add_rift(both, BalanceMode::Rac2);
    CHECK(ry3no != rift);
    CHECK(both.grant(ry3no) == orw::Result::Ok && both.grant(rift) == orw::Result::Ok);
    CHECK(both.fire(rift) == orw::Result::Ok && both.fire(rift) == orw::Result::Ok && both.fire(ry3no) == orw::Result::Ok);
    CHECK(both.state(rift)->ammo == 6 && both.state(ry3no)->ammo == 24);
    both.add_xp(rift, 2000 * rac3::kXpUnitsPerPoint);
    CHECK(both.state(rift)->level == 2 && both.state(ry3no)->level == 1 && both.state(ry3no)->xp == 0);
    CHECK(both.fire(rift) == orw::Result::Ok);

    // Either switched off for a session: the other plays on, and the first comes back as it was.
    orw::Registry only_ry3no, only_rift;
    const orw::Handle ry3no_alone = add(only_ry3no, BalanceMode::Rac3), rift_alone = add_rift(only_rift, BalanceMode::Rac2);
    CHECK(only_ry3no.load(both.save()) == orw::Result::Ok);
    CHECK(only_ry3no.fire(ry3no_alone) == orw::Result::Ok);
    CHECK(only_rift.load(only_ry3no.save()) == orw::Result::Ok);
    CHECK(only_rift.state(rift_alone)->owned && only_rift.state(rift_alone)->level == 2 && only_rift.state(rift_alone)->ammo == 7);
    CHECK(only_rift.fire(rift_alone) == orw::Result::Ok);
    CHECK(both.load(only_rift.save()) == orw::Result::Ok);
    CHECK(both.state(ry3no)->ammo == 23 && both.state(rift)->ammo == 6 && both.state(rift)->level == 2);

    // A save from before this mod had the Rift Inducer: the RY3NO is as it was and the new one not owned.
    orw::Registry before;
    const orw::Handle old = add(before, BalanceMode::Rac3);
    CHECK(before.grant(old) == orw::Result::Ok && before.fire(old) == orw::Result::Ok);
    orw::Registry now;
    const orw::Handle kept = add(now, BalanceMode::Rac3), added = add_rift(now, BalanceMode::Rac2);
    CHECK(now.load(before.save()) == orw::Result::Ok);
    CHECK(now.state(kept)->owned && now.state(kept)->ammo == 24 && !now.state(added)->owned);
}

#ifdef HAS_PAGE_GROUPS
// Both weapons are on one page with its name, and a weapon without a group is on another.
void check_page_group() {
    orw::Registry registry;
    orw::WeaponDef other;
    other.id = "other-mod/blaster";
    other.name = "Blaster";
    other.max_ammo = 200;
    orw::Handle loose = orw::kNoWeapon;
    CHECK(registry.register_weapon("other-mod", other, &loose) == orw::Result::Ok);
    add(registry, BalanceMode::Rac2);
    add_rift(registry, BalanceMode::Rac2);
    const std::vector<std::string_view> groups = registry.page_groups();
    const std::vector<orw::GroupPage> pages = orw::pages_by_group(groups, groups, 24);
    CHECK(pages.size() == 2);
    CHECK(pages[0].group == "RaC3" && pages[0].items == std::vector<std::size_t>({1, 2}));
    CHECK(pages[1].group.empty() && pages[1].items == std::vector<std::size_t>({0}));
}
#endif

}  // namespace

int main() {
#ifdef HAS_PAGE_GROUPS
    check_page_group();
#endif
    Save at_v2;
    for (const BalanceMode mode : {BalanceMode::Rac2, BalanceMode::Rac3}) {
        orw::Registry registry;
        const orw::Handle h = add(registry, mode);
        CHECK(registry.grant(h) == orw::Result::Ok);
        CHECK(registry.state(h)->ammo == 25);
        CHECK(registry.state(h)->level == 1);
        const rac3::ry3no::Balance& b = rac3::ry3no::balance(mode);
        std::uint32_t total = 0;
        for (std::size_t i = 0; i < b.xp_points.size(); ++i) {
            const std::uint32_t step = b.xp_points[i] * rac3::kXpUnitsPerPoint;
            registry.add_xp(h, step - total - 1);
            CHECK(registry.state(h)->level == i + 1);
            registry.add_xp(h, 1);
            total = step;
            CHECK(registry.state(h)->level == i + 2);
            CHECK(registry.max_ammo(h) == b.max_ammo[i + 1]);
            CHECK(registry.name(h) == (i == 3 ? "RYNOCIRATOR" : "RY3NO"));
            CHECK(registry.state(h)->ammo == b.max_ammo[i + 1]);  // a level-up fills it
            if (mode == BalanceMode::Rac3 && i == 0) at_v2 = registry.save();
        }
    }

    // A volley is one round, with no wait of the framework's own, down to none.
    {
        orw::Registry registry;
        const orw::Handle h = add(registry, BalanceMode::Rac2);
        registry.grant(h);
        for (int left = 24; left >= 0; --left) {
            CHECK(registry.fire(h) == orw::Result::Ok);
            CHECK(registry.state(h)->ammo == left);
        }
        CHECK(registry.fire(h) == orw::Result::NoAmmo);
    }

    // Saved and loaded in the same mode.
    orw::Registry same;
    const orw::Handle h = add(same, BalanceMode::Rac3);
    CHECK(same.load(at_v2) == orw::Result::Ok);
    CHECK(same.state(h)->owned && same.state(h)->level == 2 && same.state(h)->ammo == 30);

    // Loaded in RAC2 mode: the same XP is worth more levels, and nothing is lost going back.
    orw::Registry other;
    const orw::Handle o = add(other, BalanceMode::Rac2);
    CHECK(other.load(at_v2) == orw::Result::Ok);
    CHECK(other.state(o)->level == 5 && other.state(o)->ammo == 30);
    CHECK(same.load(other.save()) == orw::Result::Ok);
    CHECK(same.state(h)->level == 2 && same.state(h)->ammo == 30);

    // Switched off for a session: the framework keeps its progress.
    orw::Registry without;
    CHECK(without.load(at_v2) == orw::Result::Ok);
    const Save kept = without.save();
    CHECK(same.load(kept) == orw::Result::Ok);
    CHECK(same.state(h)->owned && same.state(h)->level == 2 && same.state(h)->ammo == 30);

    // Beside another mod's weapon: each keeps its own ammo and XP, also while either mod is away.
    const auto add_other = [](orw::Registry& registry) {
        orw::WeaponDef def;
        def.id = "other-mod/blaster";
        def.name = "Blaster";
        def.max_ammo = 200;
        def.starting_ammo = 100;
        orw::Handle other_weapon = orw::kNoWeapon;
        CHECK(registry.register_weapon("other-mod", def, &other_weapon) == orw::Result::Ok);
        return other_weapon;
    };
    for (const bool first : {true, false}) {
        orw::Registry both;
        const orw::Handle early = first ? add_other(both) : orw::kNoWeapon;
        const orw::Handle mine = add(both, BalanceMode::Rac3);
        const orw::Handle theirs = first ? early : add_other(both);
        CHECK(both.load(at_v2) == orw::Result::Ok);
        CHECK(both.grant(theirs) == orw::Result::Ok && both.fire(theirs) == orw::Result::Ok);
        CHECK(both.fire(mine) == orw::Result::Ok);
        CHECK(both.state(mine)->ammo == 29 && both.state(theirs)->ammo == 99);
        orw::Registry alone;
        const orw::Handle left = add(alone, BalanceMode::Rac3);
        CHECK(alone.load(both.save()) == orw::Result::Ok);
        CHECK(alone.fire(left) == orw::Result::Ok && alone.state(left)->ammo == 28);
        CHECK(both.load(alone.save()) == orw::Result::Ok);
        CHECK(both.state(mine)->ammo == 28 && both.state(mine)->level == 2 && both.state(theirs)->ammo == 99);
    }
    check_rift_inducer();
    check_disc_blade();
    check_annihilator();
    check_nitro_launcher();
    check_spitting_hydra();
    check_shock_blaster();
    check_n60_storm();
    check_infector();
    check_plasma_whip();
    check_suck_cannon();
    check_agents_of_doom();
    check_flux_rifle();
    check_holo_shield();
    check_qwack_o_ray();
    return report();
}
