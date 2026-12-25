// SPDX-License-Identifier: GPL-3.0-or-later
// Finds one of the game's own functions by the names OpenRAC's release_names.json has for each disc.
#pragma once

#include <string>

#include "openrac/mod.hpp"

namespace rac3 {

// `pal_address` is the PAL name without its prefix: the port spells some of them FUN_ and some
// func_, the address being the same. Null when this port has none.
template <class Function>
Function find_function(const openrac::Mod& mod, const char* ntsc, const char* ntsc2, const char* pal_address) {
    if (mod.version() != "pal") return mod.function<Function>(mod.version() == "ntsc2" ? ntsc2 : ntsc);
    if (const Function found = mod.function<Function>((std::string("func_") + pal_address).c_str())) return found;
    return mod.function<Function>((std::string("FUN_") + pal_address).c_str());
}

// Whether the level is there to be asked about. A menu puts its own data where the game keeps some of the
// level's, so a collision routine called then reads rubbish and can bring the game down.
inline bool in_play(const openrac::Mod& mod) { return mod.play_status().phase == OPENRAC_PLAY_PLAYING; }

}  // namespace rac3
