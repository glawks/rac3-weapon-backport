// SPDX-License-Identifier: GPL-3.0-or-later
// Reading RAC3's files, on small made-up ones: nothing of the game is in this repository. With
// RAC3_DATA set to the player's own data folder it also reads the real ones.
#include "check.hpp"

#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <stdexcept>
#include <string>

#include "shared/picture.hpp"
#include "shared/rac3_data.hpp"
#include "weapons/ry3no/assets.hpp"

using namespace rac3;
namespace fs = std::filesystem;

namespace {
Bytes wad(const Bytes& packets) {
    Bytes data(16, 0);
    std::memcpy(data.data(), "WAD", 3);
    data[3] = static_cast<std::uint8_t>(16 + packets.size());
    data.insert(data.end(), packets.begin(), packets.end());
    return data;
}
std::string unpacked(const Bytes& packets) {
    const Bytes data = wad(packets), out = unpack_wad(data.data(), data.size());
    return std::string(out.begin(), out.end());
}
template <class F>
bool throws(F f) {
    try {
        f();
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}
void put32(Bytes& b, std::size_t at, std::uint32_t v) {
    if (b.size() < at + 4) b.resize(at + 4);
    std::memcpy(b.data() + at, &v, 4);
}

// 40 by 40, made with Python's zlib: colour (x * x + 3 * y) % 50 at x, y.
const Bytes kPacked = {
    137, 80, 78, 71, 13, 10, 26, 10, 0, 0, 0, 13, 73, 72, 68, 82, 0, 0, 0, 40, 0, 0, 0, 40, 8, 3, 0, 0, 0, 187, 32,
    72, 95, 0, 0, 0, 150, 80, 76, 84, 69, 0, 255, 0, 5, 254, 1, 10, 253, 2, 15, 252, 3, 20, 251, 4, 25, 250, 5, 30,
    249, 6, 35, 248, 7, 40, 247, 8, 45, 246, 9, 50, 245, 10, 55, 244, 11, 60, 243, 12, 65, 242, 13, 70, 241, 14, 75,
    240, 15, 80, 239, 16, 85, 238, 17, 90, 237, 18, 95, 236, 19, 100, 235, 20, 105, 234, 21, 110, 233, 22, 115, 232,
    23, 120, 231, 24, 125, 230, 25, 130, 229, 26, 135, 228, 27, 140, 227, 28, 145, 226, 29, 150, 225, 30, 155, 224,
    31, 160, 223, 32, 165, 222, 33, 170, 221, 34, 175, 220, 35, 180, 219, 36, 185, 218, 37, 190, 217, 38, 195, 216,
    39, 200, 215, 40, 205, 214, 41, 210, 213, 42, 215, 212, 43, 220, 211, 44, 225, 210, 45, 230, 209, 46, 235, 208,
    47, 240, 207, 48, 245, 206, 49, 134, 208, 115, 240, 0, 0, 0, 1, 116, 82, 78, 83, 0, 64, 230, 216, 102, 0, 0, 2,
    131, 73, 68, 65, 84, 120, 218, 133, 148, 13, 111, 154, 64, 24, 199, 57, 61, 78, 241, 198, 139, 61, 111, 5, 58,
    36, 69, 26, 36, 69, 54, 190, 255, 151, 216, 165, 105, 182, 110, 105, 150, 173, 91, 154, 165, 237, 156, 115, 206,
    217, 55, 199, 33, 10, 28, 152, 157, 137, 232, 93, 192, 231, 231, 255, 69, 146, 0, 84, 12, 203, 79, 52, 87, 162,
    17, 137, 45, 20, 152, 88, 10, 61, 199, 182, 108, 199, 11, 37, 108, 6, 200, 138, 73, 68, 65, 27, 180, 229, 142,
    130, 63, 234, 253, 207, 244, 240, 250, 232, 230, 238, 120, 54, 95, 132, 171, 135, 167, 53, 63, 120, 135, 85, 253,
    19, 161, 223, 172, 239, 173, 118, 105, 177, 244, 213, 180, 178, 125, 212, 106, 67, 25, 117, 166, 74, 239, 215,
    139, 223, 218, 31, 227, 239, 193, 253, 195, 227, 215, 195, 181, 4, 210, 131, 51, 212, 233, 42, 51, 60, 87, 23,
    58, 76, 127, 90, 184, 125, 196, 223, 159, 165, 117, 126, 192, 250, 217, 69, 210, 13, 98, 186, 99, 160, 57, 177,
    238, 43, 30, 30, 83, 24, 216, 58, 74, 162, 112, 28, 70, 9, 210, 237, 0, 210, 49, 246, 20, 31, 28, 100, 48, 23,
    42, 135, 73, 103, 118, 238, 166, 163, 249, 98, 185, 154, 112, 152, 179, 148, 82, 189, 236, 147, 171, 148, 178,
    85, 154, 184, 58, 191, 184, 163, 101, 48, 63, 248, 204, 27, 152, 21, 121, 120, 124, 122, 94, 95, 219, 111, 51,
    202, 238, 207, 94, 9, 134, 225, 221, 147, 220, 54, 59, 201, 96, 242, 231, 49, 189, 205, 40, 135, 25, 186, 94, 16,
    203, 134, 19, 225, 33, 48, 19, 91, 246, 9, 12, 135, 84, 83, 144, 140, 20, 141, 14, 67, 72, 124, 217, 78, 76, 0,
    142, 11, 1, 248, 204, 55, 238, 116, 118, 146, 194, 228, 202, 228, 146, 109, 149, 169, 79, 222, 176, 104, 10, 115,
    91, 204, 188, 236, 175, 238, 191, 208, 20, 38, 83, 70, 70, 231, 221, 92, 50, 14, 195, 58, 245, 251, 11, 101, 242,
    37, 77, 226, 4, 226, 129, 27, 41, 246, 196, 8, 180, 112, 0, 60, 130, 38, 190, 99, 210, 1, 53, 29, 127, 130, 136,
    7, 6, 161, 22, 24, 224, 13, 96, 114, 73, 128, 204, 102, 65, 1, 115, 177, 179, 25, 99, 91, 37, 88, 131, 72, 37,
    68, 88, 178, 153, 186, 184, 220, 216, 236, 229, 22, 230, 46, 179, 217, 7, 117, 3, 83, 220, 111, 237, 131, 97, 71,
    82, 15, 107, 196, 30, 197, 138, 25, 246, 92, 232, 160, 145, 145, 120, 180, 7, 162, 192, 31, 249, 65, 4, 122, 212,
    75, 140, 17, 114, 160, 11, 212, 170, 0, 185, 205, 78, 55, 48, 231, 53, 155, 177, 90, 74, 106, 187, 120, 107, 179,
    247, 21, 155, 153, 28, 230, 166, 102, 179, 134, 224, 189, 94, 167, 127, 112, 89, 25, 33, 231, 146, 171, 37, 190,
    101, 40, 16, 8, 205, 0, 94, 85, 115, 222, 108, 179, 74, 102, 246, 231, 127, 115, 66, 170, 57, 231, 54, 27, 60,
    22, 54, 219, 53, 195, 14, 38, 207, 249, 126, 155, 9, 57, 215, 99, 71, 3, 99, 215, 36, 134, 208, 12, 224, 180,
    154, 115, 14, 35, 216, 108, 151, 25, 214, 160, 73, 195, 142, 144, 243, 37, 183, 89, 41, 51, 187, 102, 128, 66,
    206, 55, 95, 194, 45, 76, 209, 12, 146, 144, 243, 33, 142, 28, 67, 142, 3, 207, 21, 154, 1, 116, 69, 155, 53, 84,
    243, 149, 160, 76, 189, 199, 202, 159, 149, 106, 206, 115, 155, 229, 213, 124, 251, 95, 155, 177, 9, 135, 41, 55,
    195, 63, 227, 248, 86, 120, 255, 149, 211, 254, 0, 0, 0, 0, 73, 69, 78, 68, 174, 66, 96, 130,
};

// A bank with one sound: it waits 24 ticks and plays one short sample at full volume, on the left.
Bytes small_bank() {
    Bytes b;
    put32(b, 0, 3), put32(b, 4, 2), put32(b, 8, 24), put32(b, 12, 0x90), put32(b, 16, 24 + 0x90), put32(b, 20, 32);
    const std::size_t k = 24;
    b.resize(k + 0x90 + 32);
    std::memcpy(b.data() + k, "SBlk", 4);
    b[k + 0x16] = 1;
    put32(b, k + 0x1C, 0x40);
    put32(b, k + 0x20, 0x50);
    put32(b, k + 0x34, 0x60);
    b[k + 0x40] = 127, b[k + 0x44] = 1;           // the sound: its volume, one step, at 0
    put32(b, k + 0x50, 1u << 24), put32(b, k + 0x54, 24);
    const std::size_t t = k + 0x60;               // the tone
    b[t + 1] = 127, b[t + 2] = static_cast<std::uint8_t>(-60);
    b[t + 4] = 270 & 0xFF, b[t + 5] = 270 >> 8;
    b[t + 10] = 0xFF, b[t + 11] = 0;              // up at once, and stays
    const std::size_t s = k + 0x90;               // two frames of a constant
    for (std::size_t f = 0; f < 2; ++f) {
        b[s + f * 16 + 1] = f == 1 ? 1 : 0;
        for (std::size_t i = 2; i < 16; ++i) b[s + f * 16 + i] = 0x44;
    }
    return b;
}
}  // namespace

int main() {
    // Literals, a match that repeats itself, and the bytes after a match.
    CHECK(unpacked({0x01, 'a', 'b', 'c', 'd'}) == "abcd");
    CHECK(unpacked({0x01, 'a', 'b', 'c', 'd', 0x24, 3 << 2 | 1, 0, '!'}) == "abcdabcdab!");
    CHECK(unpacked({0x01, 'a', 'b', 'c', 'd', 0x40 | 3 << 2 | 0, 0}) == "abcdabc");
    CHECK(throws([] { unpacked({0x01, 'a'}); }));
    CHECK(throws([] { unpacked({0x24, 0, 0}); }));  // before the start
    CHECK(throws([] { unpack_wad(reinterpret_cast<const std::uint8_t*>("nothing at all, really"), 20); }));

    const Bytes picture = png({255, 0, 0, 128, 0, 255, 0, 255}, 2, 1);
    CHECK(picture.size() == 8 + 25 + 12 + 2 + 5 + 9 + 4 + 12 && std::memcmp(picture.data() + 1, "PNG", 3) == 0);
    CHECK(throws([] { png({1, 2, 3}, 1, 1); }));

    // Pictures: one of ours read back, and one packed by zlib with a list of colours and each filter.
    const Picture red_green = read_png(picture);
    CHECK(red_green.width == 2 && red_green.height == 1 && red_green.rgba == Bytes({255, 0, 0, 128, 0, 255, 0, 255}));
    CHECK(throws([&] { read_png(Bytes(picture.begin(), picture.begin() + 50)); }));
    const Picture packed = read_png(kPacked);
    CHECK(packed.width == 40 && packed.height == 40);
    for (std::size_t i = 0; i < packed.rgba.size() / 4; ++i) {
        const std::size_t x = i % 40, y = i / 40, v = (x * x + y * 3) % 50;
        const std::uint8_t* const c = &packed.rgba[i * 4];
        CHECK(c[0] == v * 5 && c[1] == 255 - v && c[2] == v && c[3] == (v == 0 ? 0 : 255));
    }

    const SoundBank bank(small_bank());
    const Bytes sound = bank.wav(0, 1024, 0, 1);
    const auto sample = [&](std::size_t frame, std::size_t side) {
        std::int16_t v = 0;
        std::memcpy(&v, sound.data() + 44 + frame * 4 + side * 2, 2);
        return static_cast<int>(v);
    };
    // 24 ticks of silence, then 56 samples at about half, all on the left.
    CHECK(sound.size() == 44 + (24 + 1) * 200 * 4);
    CHECK(sample(4799, 0) == 0 && sample(4830, 0) > 15000 && sample(4830, 0) < 17500 && sample(4830, 1) == 0);
    CHECK(sample(4860, 0) == 0);
    CHECK(throws([&] { bank.wav(1, 1024, 0, 1); }));
    CHECK(throws([] { SoundBank(Bytes(64, 0)); }));

    const fs::path folder = fs::temp_directory_path() / "rac3_data_test";
    fs::remove_all(folder);
    const std::string glb = R"({"images":[{"uri":"../textures/a.png"}]})";
    Bytes model;
    put32(model, 0, 0x46546C67), put32(model, 12, static_cast<std::uint32_t>(glb.size())), put32(model, 16, 0);
    model.insert(model.end(), glb.begin(), glb.end());
    write_file(folder / "data/port/ntsc/level_01/mobys/m.glb", model);
    CHECK(throws([&] { copy_model(folder / "data", "level_01/mobys/m.glb", folder / "out"); }));  // no picture
    write_file(folder / "data/port/ntsc/level_01/textures/a.png", {1, 2, 3});
    copy_model(folder / "data", "level_01/mobys/m.glb", folder / "out");
    CHECK(fs::file_size(folder / "out/level_01/textures/a.png") == 3);
    CHECK(fs::exists(folder / "out/level_01/mobys/m.glb"));
    // A picture above the folder is refused.
    CHECK(throws([&] { copy_model(folder / "data/port", "mobys/m.glb", folder / "out"); }));

    // Without any of RAC3's files everything is the mod's own.
    int lines = 0;
    const ry3no::Assets own = ry3no::own_assets();
    const ry3no::Assets none = ry3no::rac3_assets(folder / "empty", folder / "mod", [&](const std::string&) { ++lines; });
    CHECK(lines == 10 && none.icon == own.icon && none.pictures == own.pictures && none.description == own.description && none.guns[4].model.empty() && none.ray == own.ray && none.missiles.size() == 5);
    CHECK(none.missiles[0].body == own.missiles[0].body && none.noises[0].files == own.noises[0].files);

    if (const char* real = std::getenv("RAC3_DATA")) {
        for (const char* mesh : {"glow_blue.glb", "glow_orange.glb", "ribbon.glb", "ray.glb"}) write_file(folder / "mod/assets" / mesh, {1});
        const auto say = [](const std::string& line) { std::printf("%s\n", line.c_str()); };
        const ry3no::Assets a = ry3no::rac3_assets(real, folder / "mod", say);
        const ry3no::Assets again = ry3no::rac3_assets(real, folder / "mod", say);
        CHECK(a.ray != own.ray && again.ray == a.ray && a.noises[0].files.size() == 3);
        for (const ry3no::Clip& c : a.noises) {
            for (const std::string& f : c.files) CHECK(fs::file_size(folder / "mod" / f) > 10000);
        }
        for (const ry3no::Gun& g : a.guns) {
            if (!g.model.empty()) std::printf("%s: %zu bytes\n", g.model.c_str(), static_cast<std::size_t>(fs::file_size(folder / "mod" / g.model)));
        }
        for (const std::string& f : {a.icon, a.pictures[0], a.pictures[3], a.pictures[4], a.ray, a.missiles[1].glow, a.missiles[1].ribbon, a.missiles[1].body}) CHECK(fs::exists(folder / "mod" / f));
        CHECK(a.description != own.description && again.description == a.description);
        CHECK(read_png(read_file(folder / "mod" / a.icon)).width == 32);
    }
    fs::remove_all(folder);
    return report();
}
