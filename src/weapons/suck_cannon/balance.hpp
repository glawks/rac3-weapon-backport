// SPDX-License-Identifier: GPL-3.0-or-later
// The values that differ between the Suck Cannon's balance modes. V5 is the Vortex Cannon.
//
// In balance_rac2.hpp and balance_rac3.hpp every value is labelled:
//   authentic      read from RAC3's own data or code (docs/suck_cannon/SUCK_CANNON_RAC3_VALUES.md)
//   approximation  not known, or as close as the framework allows, with the reason
//   RAC2-adjusted  chosen for RAC2, with the reason
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace rac3::suck_cannon {

constexpr std::size_t kLevels = 5;

struct Balance {
    std::array<float, kLevels> damage;  // V1 to V5, of each thing it shoots
    std::array<std::int32_t, kLevels> capacity;  // how many things it holds: its ammo
    // An enemy is small enough to be taken with no more full health than this, and no larger a bounding sphere (units).
    float small_health, small_radius;
    std::array<std::uint32_t, kLevels - 1> xp_points;  // the total to reach V2 to V5
    float xp_scale;                                    // times what the game gives for a kill
    std::int32_t price;                                // bolts. It has no ammo to buy
    std::int32_t vendor_planet;                        // sold once there, or on a later planet of the story (RAC2's level number)
};

}  // namespace rac3::suck_cannon
