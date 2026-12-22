// SPDX-License-Identifier: GPL-3.0-or-later
// RAC2's own rule for when a held gun may fire. Its guns share it: see UpdateLockOnWeapon, the
// RYNO II, in rac2-decomp's src/levels/shared/L00_003C6298-charge-g8.c. Read only.
#pragma once

#include <cstdint>
#include <cstring>
#include <string_view>

namespace rac3 {

// The hero record (D_00189E20) on each disc: OpenRAC's release_names.json. 0 for an unknown disc.
constexpr std::uint32_t hero_address(std::string_view disc) {
    if (disc == "ntsc" || disc == "ntsc2") return 0x00189E20;
    if (disc == "pal") return 0x00189EA0;
    return 0;
}

// The ticks a stock gun must have been out of its holster.
constexpr std::int32_t kDrawTicks = 0x17;

// False on a ledge and in the hero's other states where guns refuse to fire, and just after drawing.
inline bool hero_may_fire(const std::uint8_t* memory, std::uint32_t hero) {
    const std::uint8_t no_firing = memory[hero + 0x22BC];  // set by hero_set_action for each state
    std::int32_t held_ticks;
    std::memcpy(&held_ticks, memory + hero + 0x1240, sizeof held_ticks);
    return no_firing == 0 && held_ticks >= kDrawTicks;
}

}  // namespace rac3
