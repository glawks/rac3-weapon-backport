// SPDX-License-Identifier: GPL-3.0-or-later
// Has this mod draw at the moment RAC2 draws its own effects: over the level and under the HUD.
//
// OpenRAC keeps the place in the game's display list of everything a picture is made of, the HUD's icons
// and text included. Drawing from a frame callback, after the list is finished, puts the next picture's
// HUD after the end of this one, and OpenRAC leaves it out.
//
// So this goes through the game's own list of draw callbacks (gfx_register_world_draw_callback, which
// RenderFrame runs right after the level and its mobys). That list takes addresses of the game's own
// functions, and a mod has none. The address given is therefore that of a function mods may hook,
// Planet_Unlock, with a number no planet has: the hook sees the number, draws, and goes no further.
#pragma once

#include <cstdint>
#include <functional>
#include <utility>

#include "openrac/games/rac2.hpp"
#include "openrac/mod.hpp"

#include "shared/game_function.hpp"

namespace rac3 {

class DrawTime {
public:
    // Only while the mod loads, as it takes two hooks. `draw` is called once for each allow(), while
    // `wanted` says there is something to draw. Another mod's hook on Planet_Unlock may see the number too,
    // so it is not sent for nothing.
    DrawTime(openrac::Mod& mod, std::function<bool()> wanted, std::function<void()> draw)
        : m_mod(mod), m_wanted(std::move(wanted)), m_draw(std::move(draw)) {
        m_register = find_function<Register>(mod, "func_0027CDC8", "func_0027D438", "0027D2B0");
        m_entry = mod.hook_entry<Carrier>();
        if (m_register == nullptr || m_entry == nullptr) {
            mod.error("some effects will be missing: this OpenRAC has no way in to the game's own drawing");
            return;
        }
        mod.hook<Carrier>([this](auto original, std::int32_t planet) {
            if (planet != kOurs) {
                original(planet);
                return;
            }
            // Not twice in a picture, nor in one this mod had no say in.
            if (std::exchange(m_allowed, false)) m_draw();
        });
        // The game empties the list at the start of a tick, before the hero's update, and leaves it be
        // while a menu lies over the level.
        mod.hook<openrac::rac2::Hero_Update>([this](auto original) {
            original();
            if (m_address != 0 && m_wanted() && here(m_address)) m_register(m_address, kOurs);
        });
    }

    // Once a level: each level's program has the function somewhere else.
    void enter_level() {
        m_address = 0;
        if (m_register == nullptr || m_entry == nullptr) return;
        for (openrac::gaddr at = kFirst; at < kLast && m_address == 0; at += 8) {
            if (here(at)) m_address = at;
        }
        if (m_address == 0) m_mod.error("some effects will be missing in this level: its program has no Planet_Unlock");
    }

    // Whether the next picture has this mod's drawing. Asked after each tick.
    void allow(bool yes) { m_allowed = yes; }

private:
    using Carrier = openrac::rac2::Planet_Unlock;
    using Register = void (*)(std::uint32_t function, std::int32_t argument);
    // Past the console's memory, as OpenRAC takes an argument inside it for the moby that draws.
    static constexpr std::int32_t kOurs = 0x52494654;
    // Where the levels' programs have it on all three discs: 0x3174xx to 0x3644xx.
    static constexpr openrac::gaddr kFirst = 0x00300000, kLast = 0x00380000;

    bool here(openrac::gaddr at) const { return m_mod.function_at<Carrier::fn>(at) == m_entry; }

    const openrac::Mod& m_mod;
    std::function<bool()> m_wanted;
    std::function<void()> m_draw;
    Register m_register = nullptr;
    Carrier::fn m_entry = nullptr;
    openrac::gaddr m_address = 0;
    bool m_allowed = false;
};

}  // namespace rac3
