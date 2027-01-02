// SPDX-License-Identifier: GPL-3.0-or-later
// A weapon as src/mod.cpp runs it.
#pragma once

#include "openrac/mod.hpp"

namespace rac3 {

class Weapon {
public:
    virtual ~Weapon() = default;
    // The level is gone, with every prop and moby in it. Comes again each tick until the next is played.
    virtual void leave_level() = 0;
    // A level's first tick.
    virtual void enter_level() = 0;
    // After each game tick.
    virtual void tick() = 0;
    // Instead of tick() while the game is paused, in a scene or loading.
    virtual void idle() {}
    // In the middle of the game's own drawing, over the level and under the HUD: the one place to call the
    // game's draw functions from (draw_time.hpp). While a menu lies over the level it comes without tick().
    virtual void draw() {}
    // Whether draw() has anything to do.
    virtual bool drawing() const { return false; }
    // Over the level, each frame.
    virtual void draw_over(const openrac_overlay&) const {}
    // The same under the HUD, or before draw_over() where this OpenRAC has no such place.
    virtual void draw_under_hud(const openrac_overlay&) const {}
};

}  // namespace rac3
