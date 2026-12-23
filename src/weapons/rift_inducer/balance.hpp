// SPDX-License-Identifier: GPL-3.0-or-later
// The values that differ between the Rift Inducer's balance modes. V5 is the Rift Ripper.
//
// In balance_rac2.hpp and balance_rac3.hpp every value is labelled:
//   authentic      from RAC3 (docs/rift_inducer/RIFT_INDUCER_BACKPORT_ANALYSIS.md)
//   RAC2-adjusted  chosen for RAC2, with the reason
//   placeholder    nobody's value yet: it only keeps the weapon usable until RAC3's data has been read
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace rac3::rift_inducer {

constexpr std::size_t kLevels = 5;

struct Balance {
    std::array<std::int32_t, kLevels> max_ammo;        // V1 to V5
    std::int32_t starting_ammo;
    std::array<std::uint32_t, kLevels - 1> xp_points;  // the total to reach V2 to V5
    std::int32_t crate_ammo;                           // rounds in one crate pickup
};

}  // namespace rac3::rift_inducer
