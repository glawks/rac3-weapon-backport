// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>

namespace rac3 {

// Which set of values a weapon uses. The player picks it for each weapon.
enum class BalanceMode { Rac2, Rac3 };

// Both games keep experience in 1/32 points: they compare a weapon table's step with xp >> 5. The
// framework's level_xp is compared with the stored number itself, so a table's step times this.
constexpr std::uint32_t kXpUnitsPerPoint = 32;

}  // namespace rac3
