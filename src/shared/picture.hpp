// SPDX-License-Identifier: GPL-3.0-or-later
// Draws a model from the player's own data as a picture for the menus. No engine calls here.
// Everything throws std::runtime_error when a file is not what it expects.
#pragma once

#include <cstddef>
#include <filesystem>

#include "shared/rac3_data.hpp"
#include "shared/vec.hpp"

namespace rac3 {

struct Picture {
    std::size_t width = 0, height = 0;
    Bytes rgba;
};

// Reads a .png of 8 bits a channel, not interlaced: OpenRAC writes no others.
Picture read_png(const Bytes& file);

// How it is looked at: which way the picture's right and up point in the model's own axes, at right
// angles to each other.
struct Pose {
    Vec right, up;
};

// The model of `file` (a .glb with its pictures beside it) as large as fits, on nothing.
Picture draw_model(const std::filesystem::path& file, const Pose& pose, std::size_t width, std::size_t height);

}  // namespace rac3
