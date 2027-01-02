// SPDX-License-Identifier: GPL-3.0-or-later
// The values that differ between the Qwack-O-Ray's balance modes. V5 is the Qwack-O-Blitzer.
//
// In balance_rac2.hpp and balance_rac3.hpp every value is labelled:
//   authentic      read from RAC3's own data or code (docs/qwack_o_ray/QWACK_O_RAY_RAC3_VALUES.md)
//   approximation  not known, or as close as the framework allows, with the reason
//   RAC2-adjusted  chosen for RAC2, with the reason
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace rac3::qwack_o_ray {

constexpr std::size_t kLevels = 5;

struct Balance {
    // V1 to V5. The health the ray takes a second, what an egg does, and five times what a duck's end and a peck do.
    std::array<float, kLevels> damage;
    std::array<std::uint32_t, kLevels - 1> xp_points;  // the total to reach V2 to V5
    float xp_scale;                                    // times what the game gives for a kill
    std::int32_t price;                                // bolts. It needs no ammo
    std::int32_t vendor_planet;                        // sold once there, or on a later planet of the story (RAC2's level number)
};

}  // namespace rac3::qwack_o_ray
