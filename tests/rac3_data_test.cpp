// SPDX-License-Identifier: GPL-3.0-or-later
// Reading RAC3's files, on small made-up ones: nothing of the game is in this repository. With
// RAC3_DATA set to the player's own data folder it also reads the real ones.
#include "check.hpp"

#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <stdexcept>
#include <string>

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
    CHECK(lines == 6 && none.guns[4].model.empty() && none.ray == own.ray && none.missiles.size() == 5);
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
        for (const std::string& f : {a.ray, a.missiles[1].glow, a.missiles[1].ribbon, a.missiles[1].body}) CHECK(fs::exists(folder / "mod" / f));
    }
    fs::remove_all(folder);
    return report();
}
