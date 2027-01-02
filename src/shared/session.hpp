// SPDX-License-Identifier: GPL-3.0-or-later
// The running game as every weapon needs it: the hero, the world, the camera, the framework's hits and
// the one controller. Each weapon keeps its own shots, effects and models.
#pragma once

#include <cstdint>
#include <string>

#include "openrac/mod.hpp"

#include "custom-weapon-framework/service.h"
#include "shared/camera.hpp"
#include "shared/damage.hpp"
#include "shared/game_enemies.hpp"
#include "shared/game_function.hpp"
#include "shared/game_particles.hpp"
#include "shared/game_world.hpp"
#include "shared/gate.hpp"
#include "shared/hero.hpp"
#include "shared/rumble.hpp"

namespace rac3 {

class Session {
public:
    Session(openrac::Mod& the_mod, std::uint32_t hero_record)
        : mod(the_mod), hero(mod.api().memory, hero_record), world(mod, hero), camera(mod), particles(mod, camera),
          enemies(mod, hero, world), seconds(mod.version() == "pal" ? 1.0f / 50.0f : 1.0f / 60.0f),
          // start_equipped_item_animation, which each level's program has a copy of.
          m_start_pose(find_function<StartPose>(mod, "func_L00_002AF568", "func_L00_002AF5E0", "L00_002AF458")) {
        if (m_start_pose == nullptr) mod.error("no firing pose: this OpenRAC has no start_equipped_item_animation");
    }

    // Whether the weapons are set up for the level that is being played, and it is.
    bool playing() const {
        const openrac_play_status now = mod.play_status();
        return now.phase == OPENRAC_PLAY_PLAYING && now.loads == loads;
    }

    bool pal() const { return mod.version() == "pal"; }

    // Where a shot leaves the held gun, short of any wall, and which way. `offset` is in the gun's own axes.
    bool muzzle(Vec offset, Vec& from, Vec& direction) {
        View now;
        if (hero.in_first_person() && camera.view(now)) {
            // As both games do: a little below and right of the eye, towards what is in the middle of
            // the view, up to 30 ahead.
            from = now.eye + now.up * -0.2f + now.left * -0.25f;
            Contact aim{now.eye + now.forward * 30.0f};
            world.shot(now.eye, aim.point, aim);
            direction = unit(aim.point - from, now.forward);
            keep_out_of_walls(now.eye, from);
            return true;
        }
        Vec gun, along;
        // The gun's own place, at the muzzle's height.
        if (!hero.muzzle(offset, from, direction) || !hero.muzzle({0.0f, 0.0f, offset.z}, gun, along)) return false;
        keep_out_of_walls(gun, from);
        return true;
    }

    void start_firing_pose() const {
        if (m_start_pose != nullptr) m_start_pose();
    }

    // Through the framework, so that the kill is the weapon's even after a switch.
    bool post(std::uint32_t weapon, Vec p, const Hit& hit) const {
        if (framework == nullptr) return false;
        orw_hit h{};
        h.size = sizeof h;
        h.victim = hit.slot;
        h.attacker = -1;  // the gun in the hero's hands
        h.mask = hit.mask;
        h.damage = hit.damage;
        const Vec v = hit.direction;
        h.position[0] = p.x, h.position[1] = p.y, h.position[2] = p.z;
        h.velocity[0] = v.x, h.velocity[1] = v.y, h.velocity[2] = v.z;
        const std::int32_t result = framework->post_hit_ex(weapon, &h);
        if (result != ORW_E_UNAVAILABLE) return result == ORW_OK;
        // His hands are empty (or the victim is gone): the hit still lands, as his own.
        h.attacker = mod.moby_slot_of(hero.body());
        return h.attacker >= 0 && framework->post_hit_ex(weapon, &h) == ORW_OK;
    }

    // Once a tick, before the weapons.
    void look() {
        // Without a camera only the way some of the effects face differs.
        if (!camera.view(view)) view = {hero.position(), {1.0f, 0.0f, 0.0f}, {}, {}};
    }

    // The first controller's motors, by the player's own rumble setting. Once a tick.
    void tick_rumble() {
        const Rumble::Motors now = rumble.tick();
        // OpenRAC keeps a command for a fifth of a second, so the last one is taken back.
        const bool any = now.large > 0 || now.small;
        if (any || m_rumbled) mod.set_motors(0, now.small ? 1 : 0, now.large);
        m_rumbled = any;
    }

    openrac::Mod& mod;
    Hero hero;
    GameWorld world;
    Camera camera;
    View view;  // this tick's
    GameParticles particles;
    GameEnemies enemies;  // one for all, so that no two weapons take out the same enemy
    Rumble rumble;
    Gate gate;  // one user at a time
    std::uint32_t buttons = 0;  // held on the first controller, as OPENRAC_PAD_*: for a weapon that src/mod.cpp takes them for
    const orw_service_v1* framework = nullptr;
    const float seconds;  // in a game tick
    std::uint32_t loads = 0;  // which level the weapons are set up for, by play_status().loads

private:
    using StartPose = void (*)();

    // RAC3 starts a missile at the wall when one stands between the gun and its muzzle, and has it go
    // off there. Starting it just short of that wall has its first tick do the same.
    void keep_out_of_walls(Vec gun, Vec& muzzle) {
        Contact wall;
        if (world.shot(gun, muzzle, wall)) muzzle = wall.point - unit(muzzle - gun) * 0.05f;
    }

    StartPose m_start_pose;
    bool m_rumbled = false;
};

}  // namespace rac3
