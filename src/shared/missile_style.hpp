// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>

namespace rac3 {

// What a missile looks like. Meshes are paths in the mod's folder.
struct MissileStyle {
    std::string body;           // along +X
    float body_scale = 1.0f;
    std::string glow;           // three squares across +X, the widest 2 to each side
    float glow_behind = 0.0f;   // units
    std::string ribbon;         // with 4 joints, 1 to each side across Y. Empty for none
    float ribbon_half = 0.0f;   // its half width where it starts
};

}  // namespace rac3
