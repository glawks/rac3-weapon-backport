// SPDX-License-Identifier: GPL-3.0-or-later
// The values that differ between the RY3NO's balance modes. V5 is the RYNOCIRATOR.
//
// In balance_rac2.hpp and balance_rac3.hpp every value is labelled:
//   authentic      read from RAC3's own data (docs/ry3no/RY3NO_STAGE0_RESULTS.md)
//   approximation  as close as the framework allows, with the reason
//   RAC2-adjusted  chosen for RAC2, with the reason
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace rac3::ry3no {

constexpr std::size_t kLevels = 5;

struct Balance {
    std::array<std::int32_t, kLevels> max_ammo;         // V1 to V5
    std::int32_t starting_ammo;
    std::array<std::uint32_t, kLevels - 1> xp_points;   // the total to reach V2 to V5
    float xp_scale;                                     // times what the game gives for a kill
    std::array<float, kLevels> seconds_between_shots;   // V1 to V5, for a whole volley
    // V1: a missile's hit on what it meets. V2 on: its hit on everything in reach, with no other.
    std::array<float, kLevels> damage;
    float first_splash;                                 // V1: to everything in reach besides
    std::int32_t crate_ammo;                            // rounds in one crate pickup
    std::int32_t price, ammo_price;                     // bolts, for the weapon and for a round
    std::int32_t vendor_planet;                         // sold once there, or on a later planet of the story (RAC2's level number)
};

}  // namespace rac3::ry3no
