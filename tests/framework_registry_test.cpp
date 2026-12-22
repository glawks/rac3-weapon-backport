// SPDX-License-Identifier: GPL-3.0-or-later
// The RY3NO in the framework's own registry: levels, caps, saves, both modes, switched off and on.
// Built only with -DORW_FRAMEWORK_DIR. The copy below follows svc_register in its src/mod/main.cpp.
#include "check.hpp"

#include <vector>

#include "core/registry.hpp"
#include "weapons/ry3no/ry3no.hpp"

using rac3::BalanceMode;
using Save = std::vector<std::uint8_t>;

namespace {

const rac3::ry3no::Assets kAssets;  // the description points into it

orw::Handle add(orw::Registry& registry, BalanceMode mode) {
    const orw_weapon_desc d = rac3::ry3no::describe(mode, kAssets);
    orw::WeaponDef def;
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
    for (std::uint32_t i = 0; i < d.level_count; ++i) def.level_name.push_back(d.level_name[i] != nullptr ? d.level_name[i] : "");
    orw::Handle h = orw::kNoWeapon;
    CHECK(registry.register_weapon(d.owner, def, &h) == orw::Result::Ok);
    return h;
}

}  // namespace

int main() {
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
    return report();
}
