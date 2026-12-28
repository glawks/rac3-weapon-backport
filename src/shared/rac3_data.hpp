// SPDX-License-Identifier: GPL-3.0-or-later
// Reads pictures, models and sounds from the player's own RAC3, as OpenRAC prepared it, and writes
// them where OpenRAC lets a mod load files from. None of it is shipped with the mod. No engine calls
// here. Everything throws std::runtime_error when the data is not what it expects.
#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "shared/effect_picture.hpp"

namespace rac3 {

using Bytes = std::vector<std::uint8_t>;

Bytes read_file(const std::filesystem::path& path);
void write_file(const std::filesystem::path& path, const Bytes& data);

// The games' own compression ("WAD").
Bytes unpack_wad(const std::uint8_t* data, std::size_t size);

// RGBA pixels as a .png.
Bytes png(const Bytes& rgba, int width, int height);

// A sound bank, and one of its sounds played into a .wav.
class SoundBank {
public:
    explicit SoundBank(Bytes data);

    // How the game asks for the sound: 1024 is full volume, and pitch is in 128ths of a semitone.
    // Where the sound picks at random, `seed` picks.
    Bytes wav(std::size_t sound, int volume, int pitch, std::uint32_t seed) const;
    // The same for one that goes on until it is stopped: some seconds from its middle, which can be
    // played over and over without a seam.
    Bytes loop(std::size_t sound, int volume, int pitch, std::uint32_t seed) const;

private:
    // Left and right in turn. With `held` nothing ends its loops but the longest it plays.
    std::vector<float> played(std::size_t sound, int volume, int pitch, std::uint32_t seed, bool held) const;

    Bytes m_data;
    std::size_t m_block = 0, m_samples = 0;
};

// One level of the disc.
class Rac3Level {
public:
    explicit Rac3Level(const std::filesystem::path& file);

    // Effect picture `number` as it is, and as a .png.
    EffectPicture effect(int number) const;
    Bytes effect_picture(int number) const;
    // Picture `number` of the particles, which have a list of their own.
    EffectPicture particle(int number) const;
    // The icon of picture id `id` as the HUD draws it, as a .png.
    Bytes icon(int id) const;
    // Text `id` in the disc's first language, without its colours and the like. Empty for none.
    std::string text(int id) const;
    SoundBank sounds() const;
    // Which of the bank's sounds is sound `number` of moby class `moby_class`.
    std::size_t sound_of(int moby_class, int number) const;

private:
    Bytes section(std::size_t number) const;
    EffectPicture picture_at(std::size_t palette, std::size_t pixels, std::size_t width, std::size_t height) const;

    Bytes m_file, m_index, m_core;
    std::size_t m_bank_end = 0;
};

// The sound bank of the gun of class `gun`. `lumps` is the disc's folder of them.
SoundBank gun_sounds(const std::filesystem::path& lumps, int gun);

// Copies port/<version>/<model> (the first version that has it) and the pictures it names under
// `to`, which keeps their places. Returns the model's path in `to`.
std::filesystem::path copy_model(const std::filesystem::path& data, const std::string& model,
                                 const std::filesystem::path& to);

}  // namespace rac3
