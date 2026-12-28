// SPDX-License-Identifier: GPL-3.0-or-later
// The values that differ between the Spitting Hydra's balance modes. V5 is the Tempest.
//
// In balance_rac2.hpp and balance_rac3.hpp every value is labelled:
//   authentic      read from RAC3's own data or code (docs/spitting_hydra/SPITTING_HYDRA_RAC3_VALUES.md)
//   approximation  not known, or as close as the framework allows, with the reason
//   RAC2-adjusted  chosen for RAC2, with the reason
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace rac3::spitting_hydra {

constexpr std::size_t kLevels = 5;

struct Balance {
    std::array<float, kLevels> damage;                 // of each arc, V1 to V5
    float last_bolt;                                   // of V5's bolt. V1 to V4's does half of an arc's
    std::array<std::int32_t, kLevels> max_ammo;
    std::int32_t starting_ammo;
    std::array<std::uint32_t, kLevels - 1> xp_points;  // the total to reach V2 to V5
    float xp_scale;                                    // times what the game gives for a kill
    std::int32_t crate_ammo;                           // rounds in one crate pickup
    std::int32_t price, ammo_price;                    // bolts, for the weapon and for a round
    std::int32_t vendor_planet;                        // sold once there, or on a later planet of the story (RAC2's level number)
};

}  // namespace rac3::spitting_hydra
