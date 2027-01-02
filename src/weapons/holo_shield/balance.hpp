// SPDX-License-Identifier: GPL-3.0-or-later
// The values that differ between the Holo Shield Glove's balance modes. V5 is the Ultrashield Launcher.
//
// In balance_rac2.hpp and balance_rac3.hpp every value is labelled:
//   authentic      read from RAC3's own data or code (docs/holo_shield/HOLO_SHIELD_RAC3_VALUES.md)
//   approximation  not known, or as close as the framework allows, with the reason
//   RAC2-adjusted  chosen for RAC2, with the reason
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace rac3::holo_shield {

constexpr std::size_t kLevels = 5;

struct Balance {
    std::array<float, kLevels> damage;  // V1 to V5. Only V3's and V4's lightning and V5's pulses do it
    float pulse;                        // the part of it that one of V5's pulses does
    float landing;                      // to what a shield comes down on
    float drain;                        // to an enemy it drains, each time
    int hits;                           // that a shield stops
    std::array<std::int32_t, kLevels> max_ammo;
    std::int32_t starting_ammo;
    std::array<std::uint32_t, kLevels - 1> xp_points;  // the total to reach V2 to V5
    float xp_scale;                                    // times what the game gives for a kill
    std::int32_t crate_ammo;                           // rounds in one crate pickup
    std::int32_t price, ammo_price;                    // bolts, for the weapon and for a round
    std::int32_t vendor_planet;                        // sold once there, or on a later planet of the story (RAC2's level number)
};

}  // namespace rac3::holo_shield
