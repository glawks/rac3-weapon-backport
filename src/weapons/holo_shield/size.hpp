// SPDX-License-Identifier: GPL-3.0-or-later
// How large RAC3's shield is, which its model, its mesh and its rules share.
#pragma once

namespace rac3::holo_shield {

constexpr float kModelScale = 0.014550863765180111f * 3.25f;  // its class's own (+0x24), as holo_shield_spawn has it
constexpr float kRim = 22963.0f / 1024.0f * kModelScale;  // of its collision mesh, by how long its axes are
constexpr float kHalfThick = 2958.0f / 1024.0f * kModelScale;

}  // namespace rac3::holo_shield
