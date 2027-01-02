// SPDX-License-Identifier: GPL-3.0-or-later
// Reading RAC3's files, on small made-up ones: nothing of the game is in this repository. With
// RAC3_DATA set to the player's own data folder it also reads the real ones.
#include "check.hpp"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <stdexcept>
#include <string>

#include "shared/picture.hpp"
#include "shared/rac3_data.hpp"
#include "weapons/annihilator/assets.hpp"
#include "weapons/infector/assets.hpp"
#include "weapons/infector/pictures.hpp"
#include "weapons/plasma_whip/assets.hpp"
#include "weapons/plasma_whip/pictures.hpp"
#include "weapons/agents_of_doom/assets.hpp"
#include "weapons/agents_of_doom/pictures.hpp"
#include "weapons/flux_rifle/assets.hpp"
#include "weapons/flux_rifle/pictures.hpp"
#include "weapons/holo_shield/assets.hpp"
#include "weapons/holo_shield/pictures.hpp"
#include "weapons/qwack_o_ray/assets.hpp"
#include "weapons/qwack_o_ray/pictures.hpp"
#include "weapons/suck_cannon/assets.hpp"
#include "weapons/suck_cannon/pictures.hpp"
#include "weapons/n60_storm/assets.hpp"
#include "weapons/n60_storm/pictures.hpp"
#include "weapons/nitro_launcher/assets.hpp"
#include "weapons/nitro_launcher/pictures.hpp"
#include "weapons/rift_inducer/assets.hpp"
#include "weapons/rift_inducer/pictures.hpp"
#include "weapons/ry3no/assets.hpp"
#include "weapons/shock_blaster/assets.hpp"
#include "weapons/shock_blaster/pictures.hpp"
#include "weapons/spitting_hydra/assets.hpp"
#include "weapons/spitting_hydra/pictures.hpp"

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

// A level with one effect picture, 8 by 16: section 1 lists it and section 9 holds it.
Bytes small_level() {
    constexpr std::size_t kIndex = 0x100, kCore = 0x200, kStart = 2048;
    Bytes b;
    put32(b, 0x10, 1);
    put32(b, kStart + 1 * 8, kIndex), put32(b, kStart + 1 * 8 + 4, 0x90);
    put32(b, kStart + 9 * 8, kCore), put32(b, kStart + 9 * 8 + 4, 16 + 1024 + 8 * 16);
    const std::size_t index = kStart + kIndex, core = kStart + kCore;
    put32(b, index + 0x58, 1), put32(b, index + 0x5C, 0x80), put32(b, index + 0x68, 16);
    put32(b, index + 0x80, 0), put32(b, index + 0x84, 1024), put32(b, index + 0x88, 8), put32(b, index + 0x8C, 16);
    b.resize(core + 16 + 1024 + 8 * 16);
    for (std::size_t i = 0; i < 1024; ++i) b[core + 16 + i] = static_cast<std::uint8_t>(i / 8);
    for (std::size_t i = 0; i < 128; ++i) b[core + 16 + 1024 + i] = static_cast<std::uint8_t>(i);
    return b;
}

// A gun as OpenRAC exports one: two triangles, the second glowing, and three movements of 0.25, 0 and 0.5 seconds.
Bytes small_gun() {
    std::string json = R"({"bufferViews":[{"buffer":0,"byteLength":24},{"buffer":0,"byteOffset":24,"byteLength":24}],)"
                       R"("accessors":[{"bufferView":0,"componentType":5126,"count":6,"type":"SCALAR"},{"bufferView":1,"componentType":5125,"count":6,"type":"SCALAR"},)"
                       R"({"componentType":5126,"count":2,"type":"SCALAR","max":[0.25]},{"componentType":5126,"count":1,"type":"SCALAR","max":[0]},)"
                       R"({"componentType":5126,"count":2,"type":"SCALAR","max":[0.5]}],)"
                       R"("images":[{"uri":"../textures/a.png"}],"samplers":[{"wrapS":10497}],"textures":[{"source":0,"sampler":0}],)"
                       R"("materials":[{"name":"skin","pbrMetallicRoughness":{"baseColorTexture":{"index":0}}}],"nodes":[{"name":"joint_000"}],"skins":[{"joints":[0]}],)"
                       R"("animations":[{"samplers":[{"input":2,"output":0}]},{"samplers":[{"input":3,"output":0}]},{"samplers":[{"input":3,"output":0},{"input":4,"output":0}]}],)"
                       R"("meshes":[{"primitives":[{"attributes":{"_LIGHT_SLOT":0},"indices":1,"material":0}]}],"buffers":[{"byteLength":48}]})";
    json.resize((json.size() + 3) / 4 * 4, ' ');
    Bytes b;
    put32(b, 0, 0x46546C67), put32(b, 4, 2), put32(b, 8, static_cast<std::uint32_t>(28 + json.size() + 48));
    put32(b, 12, static_cast<std::uint32_t>(json.size())), put32(b, 16, 0x4E4F534A);
    b.insert(b.end(), json.begin(), json.end());
    put32(b, b.size(), 48), put32(b, b.size(), 0x004E4942);
    for (int i = 0; i < 6; ++i) {
        const float slot = i >= 3 ? -2.0f : -1.0f;
        std::uint32_t bits = 0;
        std::memcpy(&bits, &slot, 4);
        put32(b, b.size(), bits);
    }
    for (std::uint32_t i = 0; i < 6; ++i) put32(b, b.size(), i);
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

    // One that goes on: its end over its start, a quarter of it here.
    const Bytes loop = bank.loop(0, 1024, 0, 1);
    CHECK(loop.size() == 44 + 5000 * 4 - 1250 * 4);

    const fs::path level = folder / "level.bin";
    write_file(level, small_level());
    const EffectPicture effect = Rac3Level(level).effect(0);
    CHECK(effect.valid() && effect.width == 8 && effect.height == 16 && effect.pixels[9] == 9);
    CHECK(effect.palette[8 * 4] == 4);
    const Picture shown = read_png(Rac3Level(level).effect_picture(0));
    // Point 8 has colour 8, which the console keeps in place 16.
    CHECK(shown.height == 16 && shown.rgba[8 * 4] == 8 && shown.rgba[8 * 4 + 3] == 16);
    CHECK(std::fabs(effect.opacity(0.5f / 8, 1.5f / 16) - 8.0f / 128) < 1e-4f);
    CHECK(throws([&] { Rac3Level(level).effect(1); }));

    // Without any of RAC3's files everything is the mod's own.
    int parts = 0;
    const rift_inducer::Assets plain = rift_inducer::own_assets();
    const rift_inducer::Assets bare = rift_inducer::rac3_assets(folder / "empty", folder / "mod", [&](const std::string&) { ++parts; });
    CHECK(parts == 8 && bare.icon == plain.icon && bare.menu_pictures == plain.menu_pictures && bare.description == plain.description);
    CHECK(bare.guns.size() == 5 && bare.guns[0].model.empty() && bare.guns[4].model.empty());
    CHECK(bare.pictures.size() == rift_inducer::kArts && bare.pictures[0].pixels == plain.pictures[0].pixels);
    CHECK(bare.noises[4].file == "assets/rift_open.wav" && bare.noises[4].range == 40.0f);
    int lines = 0;
    const ry3no::Assets own = ry3no::own_assets();
    const ry3no::Assets none = ry3no::rac3_assets(folder / "empty", folder / "mod", [&](const std::string&) { ++lines; });
    CHECK(lines == 10 && none.icon == own.icon && none.pictures == own.pictures && none.description == own.description && none.guns[4].model.empty() && none.ray == own.ray && none.missiles.size() == 5);
    CHECK(none.missiles[0].body == own.missiles[0].body && none.noises[0].files == own.noises[0].files);

    // Its guns from made-up files, V5's first.
    const auto give = [&](int c) { write_file(folder / "data/port/ntsc/level_01/mobys" / ("moby_" + std::to_string(c) + ".glb"), small_gun()); };
    const auto rift_from = [&] { return rift_inducer::rac3_assets(folder / "data", folder / "guns", [](const std::string&) {}); };
    give(6250);
    CHECK(rift_from().guns[0].model.empty() && !rift_from().guns[4].model.empty());
    for (const int c : {7271, 216336, 216337, 216338}) give(c);
    for (int again = 0; again < 2; ++again) {
        const rift_inducer::Assets a = rift_from();
        for (const rift_inducer::Gun& g : a.guns) {
            CHECK(fs::exists(folder / "guns" / g.model) && fs::exists(folder / "guns" / g.glow) && g.model != g.glow);
            CHECK(g.unfold == 0.25f && g.recoil == 0.5f && fs::exists(folder / "guns" / g.whole));
        }
        CHECK(a.guns[3].model != a.guns[0].model && a.guns[0].scale == 0.0420954f && a.guns[4].scale == 0.0497331f);
        CHECK(fs::file_size(folder / "guns" / a.guns[3].model) > fs::file_size(folder / "guns" / a.guns[0].model));
        write_file(folder / "data/port/ntsc/level_01/mobys/moby_6250.glb", {});  // made once
    }

    // The Annihilator's, and what it fires.
    for (const int c : {6244, 199904, 199905, 199906, 6279, 6292, 6295}) give(c);
    const annihilator::Assets fired = annihilator::rac3_assets(folder / "data", folder / "guns", [](const std::string&) {});
    for (const annihilator::Gun& g : fired.guns) {
        CHECK(fs::exists(folder / "guns" / g.model) && fs::exists(folder / "guns" / g.glow) && fs::exists(folder / "guns" / g.whole));
        CHECK(g.recoil == 0.5f && g.recoil_speed == (&g == &fired.guns[4] ? 2.0f : 1.0f));
    }
    CHECK(fired.guns[0].scale == 0.0612540f && fired.guns[4].scale == 0.0508839f && fired.guns[3].model != fired.guns[0].model);
    CHECK(fs::exists(folder / "guns" / fired.rocket.mesh) && fired.rocket.mesh == fired.last_rocket.mesh && fired.last_rocket.scale == 1.6f * fired.rocket.scale);
    CHECK(fs::exists(folder / "guns" / fired.mine.mesh) && fired.heavy_mine.scale == 2.0f * fired.mine.scale);
    CHECK(fired.seeker.mesh == "assets/missile.glb");  // it was not among them

    // The Nitro Launcher's, and its charge.
    for (const int c : {6245, 199920, 199921, 199922, 6277, 6234}) give(c);
    const nitro_launcher::Assets lobbed = nitro_launcher::rac3_assets(folder / "data", folder / "guns", [](const std::string&) {});
    for (const nitro_launcher::Gun& g : lobbed.guns) {
        CHECK(fs::exists(folder / "guns" / g.model) && fs::exists(folder / "guns" / g.glow) && fs::exists(folder / "guns" / g.whole));
        CHECK(g.unfold == 0.25f && g.kick == 0.5f && g.rest == 0.0f);  // its second is a still one
    }
    CHECK(lobbed.guns[0].scale == 0.0511215f && lobbed.guns[4].scale == 0.0558938f && lobbed.guns[3].model != lobbed.guns[0].model);
    CHECK(fs::exists(folder / "guns" / lobbed.charge.mesh) && lobbed.charge.scale == 0.00789418f * 1.25f);
    CHECK(lobbed.pictures.size() == nitro_launcher::kArts);

    // The Spitting Hydra's.
    for (const int c : {6222, 199552, 199553, 199554, 6991}) give(c);
    const spitting_hydra::Assets storm = spitting_hydra::rac3_assets(folder / "data", folder / "guns", [](const std::string&) {});
    for (const spitting_hydra::Gun& g : storm.guns) {
        CHECK(fs::exists(folder / "guns" / g.model) && fs::exists(folder / "guns" / g.glow) && fs::exists(folder / "guns" / g.whole));
        CHECK(g.unfold == 0.25f && g.charge == 0.5f && g.rest == 0.0f);
    }
    CHECK(storm.pictures.size() == spitting_hydra::kArts);

    // The Shock Blaster's. V4's looks like V3's.
    for (const int c : {6243, 199888, 199889, 6274}) give(c);
    const shock_blaster::Assets shock = shock_blaster::rac3_assets(folder / "data", folder / "guns", [](const std::string&) {});
    for (const shock_blaster::Gun& g : shock.guns) {
        CHECK(fs::exists(folder / "guns" / g.model) && fs::exists(folder / "guns" / g.glow) && fs::exists(folder / "guns" / g.whole));
        CHECK(g.unfold == 0.25f && g.rest == 0.0f);
    }
    const auto weight = [&](std::size_t at) { return fs::file_size(folder / "guns" / shock.guns[at].model); };
    CHECK(weight(1) > weight(0) && weight(2) > weight(1) && weight(3) == weight(2));
    CHECK(shock.guns[3].scale == 0.0569121577f && shock.guns[4].scale == 0.0514125898f && shock.pictures.size() == shock_blaster::kArts);

    // The N60 Storm's, and the bullets of its fifth level.
    for (const int c : {6334, 201344, 201345, 6223, 6273}) give(c);
    const n60_storm::Assets bullets = n60_storm::rac3_assets(folder / "data", folder / "guns", [](const std::string&) {});
    for (const n60_storm::Gun& g : bullets.guns) {
        CHECK(fs::exists(folder / "guns" / g.model) && fs::exists(folder / "guns" / g.glow) && fs::exists(folder / "guns" / g.whole));
        CHECK(g.unfold == 0.25f);
    }
    const auto size = [&](std::size_t at) { return fs::file_size(folder / "guns" / bullets.guns[at].model); };
    CHECK(size(1) > size(0) && size(2) > size(1) && size(3) == size(2) && bullets.guns[3].kick == 0.0f);
    CHECK(fs::exists(folder / "guns" / bullets.bullet.mesh) && !bullets.bullet.turns && bullets.pictures.size() == n60_storm::kArts);

    // The Infector's, which gets a part more at each level, and its blob.
    for (const int c : {6241, 199856, 199857, 199858, 6278, 7685}) give(c);
    const infector::Assets blobs = infector::rac3_assets(folder / "data", folder / "guns", [](const std::string&) {});
    const auto heavy = [&](std::size_t at) { return fs::file_size(folder / "guns" / blobs.guns[at].model); };
    for (const infector::Gun& g : blobs.guns) CHECK(fs::exists(folder / "guns" / g.glow) && fs::exists(folder / "guns" / g.whole) && g.unfold == 0.25f && g.kick == 0.5f);
    CHECK(heavy(1) > heavy(0) && heavy(2) > heavy(1) && heavy(3) > heavy(2));
    CHECK(fs::exists(folder / "guns" / blobs.blob.mesh) && blobs.blob.scale == 1.0f && blobs.pictures.size() == infector::kArts);

    // The Plasma Whip's handle and links.
    for (const int c : {6211, 6202, 6204}) give(c);
    const plasma_whip::Assets lash = plasma_whip::rac3_assets(folder / "data", folder / "guns", [](const std::string&) {});
    for (const std::string& f : {lash.handle.model, lash.handle.glow, lash.handle.whole, lash.link.mesh, lash.tip.mesh}) CHECK(fs::exists(folder / "guns" / f));
    CHECK(lash.handle.scale < 0.012f && lash.link.scale < 0.009f && lash.pictures.size() == plasma_whip::kArts);

    // The Suck Cannon's, which gets a part more at each level.
    for (const int c : {6235, 199760, 199761, 199764, 6290}) give(c);
    const suck_cannon::Assets sucks = suck_cannon::rac3_assets(folder / "data", folder / "guns", [](const std::string&) {});
    const auto grown = [&](std::size_t at) { return fs::file_size(folder / "guns" / sucks.guns[at].model); };
    for (const suck_cannon::Gun& g : sucks.guns) CHECK(fs::exists(folder / "guns" / g.glow) && fs::exists(folder / "guns" / g.whole) && g.unfold == 0.25f && g.rest == 0.0f);
    CHECK(grown(1) > grown(0) && grown(2) > grown(1) && grown(3) > grown(2) && sucks.pictures.size() == suck_cannon::kArts);

    // The Agents of Doom's. These made-up ones have too few joints and movements for an agent, which is the mod's own then.
    for (const int c : {6226, 6227, 6874, 209984, 209986, 209987, 2690}) give(c);
    const agents_of_doom::Assets doom = agents_of_doom::rac3_assets(folder / "data", folder / "guns", [](const std::string&) {});
    for (const std::string& f : {doom.glove.mesh, doom.pod.mesh, doom.rocket.mesh}) CHECK(f.rfind("rac3/agents_of_doom-1/", 0) == 0 && fs::exists(folder / "guns" / f));
    CHECK(!doom.moves && doom.agents[2].mesh == agents_of_doom::own_assets().agents[2].mesh && doom.pictures.size() == agents_of_doom::kArts);

    // The Flux Rifle's, which gets a part more at V2, V3 and V4.
    for (const int c : {3076, 149216, 149217, 149218}) give(c);
    const flux_rifle::Assets snipes = flux_rifle::rac3_assets(folder / "data", folder / "guns", [](const std::string&) {});
    const auto laden = [&](std::size_t at) { return fs::file_size(folder / "guns" / snipes.guns[at].model); };
    CHECK(laden(1) > laden(0) && laden(2) > laden(1) && laden(3) > laden(2) && snipes.guns[4].model == snipes.guns[3].model && snipes.guns[0].unfold == 0.25f);
    CHECK(snipes.pictures.size() == flux_rifle::kArts && snipes.lenses.size() == flux_rifle::kLenses);

    // The Holo Shield Glove's, which gets a part more at V2, V3 and V4, and is another at V5.
    for (const int c : {6248, 199968, 199969, 199970, 7269, 6253}) give(c);
    const holo_shield::Assets shields = holo_shield::rac3_assets(folder / "data", folder / "guns", [](const std::string&) {});
    const auto worn = [&](std::size_t at) { return fs::file_size(folder / "guns" / shields.gloves[at].mesh); };
    CHECK(worn(1) > worn(0) && worn(2) > worn(1) && worn(3) > worn(2) && worn(4) < worn(3) && shields.shield.mesh.rfind("rac3/holo_shield-1/", 0) == 0);
    CHECK(shields.pictures.size() == holo_shield::kArts && fs::exists(folder / "guns" / shields.shield.mesh));

    // The Qwack-O-Ray's, which gets a part more at V2, V3 and V4. The made-up duck has too few joints and movements for V5's.
    for (const int c : {6256, 200096, 200097, 200098, 7267, 7107, 213712, 6299, 7486, 7257, 428}) give(c);
    const qwack_o_ray::Assets ducks = qwack_o_ray::rac3_assets(folder / "data", folder / "guns", [](const std::string&) {});
    const auto built = [&](std::size_t at) { return fs::file_size(folder / "guns" / ducks.guns[at].model); };
    for (const qwack_o_ray::Gun& g : ducks.guns) CHECK(fs::exists(folder / "guns" / g.glow) && fs::exists(folder / "guns" / g.whole) && g.unfold == 0.25f);
    CHECK(built(1) > built(0) && built(2) > built(1) && built(3) > built(2) && ducks.pictures.size() == qwack_o_ray::kArts);
    for (const qwack_o_ray::Shape* s : {&ducks.ducks[0], &ducks.ducks[1], &ducks.ducks[2], &ducks.egg, &ducks.feather}) CHECK(s->mesh.rfind("rac3/qwack_o_ray-1/", 0) == 0 && fs::exists(folder / "guns" / s->mesh));
    CHECK(ducks.ducks[0].moves && !ducks.ducks[3].moves && ducks.ducks[3].mesh == qwack_o_ray::own_assets().ducks[3].mesh);
    CHECK(fs::file_size(folder / "guns" / ducks.ducks[1].mesh) > fs::file_size(folder / "guns" / ducks.ducks[0].mesh));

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
        const rift_inducer::Assets rift = rift_inducer::rac3_assets(real, folder / "mod", say);
        CHECK(rift.icon != a.icon && read_png(read_file(folder / "mod" / rift.icon)).width == 32 && rift.menu_pictures[3] != rift.menu_pictures[0]);
        std::printf("%s\n", rift.description.c_str());
        for (const EffectPicture& p : rift.pictures) {
            std::printf("picture %d by %d\n", p.width, p.height);
            CHECK(p.valid());
        }
        for (const rift_inducer::Clip& c : rift.noises) CHECK(fs::file_size(folder / "mod" / c.file) > 1000);
        const annihilator::Assets rockets = annihilator::rac3_assets(real, folder / "mod", say);
        for (const annihilator::Clip& c : rockets.noises) CHECK(fs::file_size(folder / "mod" / c.file) > 1000);
        CHECK(read_png(read_file(folder / "mod" / rockets.icon)).width == 32 && !rockets.guns[4].model.empty());
        const spitting_hydra::Assets hydra = spitting_hydra::rac3_assets(real, folder / "mod", say);
        for (const spitting_hydra::Clip& c : hydra.noises) CHECK(fs::file_size(folder / "mod" / c.file) > 1000);
        CHECK(read_png(read_file(folder / "mod" / hydra.icon)).width == 32);
        for (const EffectPicture& p : hydra.pictures) CHECK(p.valid());
        std::printf("%s\n", hydra.description.c_str());
        const shock_blaster::Assets blaster = shock_blaster::rac3_assets(real, folder / "mod", say);
        for (const shock_blaster::Clip& c : blaster.noises) CHECK(fs::file_size(folder / "mod" / c.file) > 1000);
        CHECK(read_png(read_file(folder / "mod" / blaster.icon)).width == 32);
        for (const EffectPicture& p : blaster.pictures) CHECK(p.valid());
        std::printf("%s\n", blaster.description.c_str());
        const n60_storm::Assets n60 = n60_storm::rac3_assets(real, folder / "mod", say);
        for (const n60_storm::Clip& c : n60.noises) CHECK(fs::file_size(folder / "mod" / c.file) > 1000);
        CHECK(read_png(read_file(folder / "mod" / n60.icon)).width == 32);
        for (const EffectPicture& p : n60.pictures) CHECK(p.valid());
        std::printf("%s\n", n60.description.c_str());
        const infector::Assets infects = infector::rac3_assets(real, folder / "mod", say);
        for (const infector::Sound& c : infects.sounds) {
            for (const std::string& f : c.files) CHECK(fs::file_size(folder / "mod" / f) > 1000);
        }
        CHECK(infects.sounds[6].files.size() == 3 && read_png(read_file(folder / "mod" / infects.icon)).width == 32);
        for (const EffectPicture& p : infects.pictures) {
            std::printf("picture %d by %d\n", p.width, p.height);
            CHECK(p.valid());
        }
        std::printf("%s\n", infects.description.c_str());
        const plasma_whip::Assets lashes = plasma_whip::rac3_assets(real, folder / "mod", say);
        for (const plasma_whip::Sound& c : lashes.sounds) CHECK(fs::file_size(folder / "mod" / c.file) > 1000);
        CHECK(read_png(read_file(folder / "mod" / lashes.icon)).width == 32);
        for (const EffectPicture& p : lashes.pictures) CHECK(p.valid());
        std::printf("%s\n", lashes.description.c_str());
        const suck_cannon::Assets vortex = suck_cannon::rac3_assets(real, folder / "mod", say);
        for (const suck_cannon::Sound& c : vortex.sounds) {
            std::printf("%s: %zu bytes\n", c.file.c_str(), static_cast<std::size_t>(fs::file_size(folder / "mod" / c.file)));
            CHECK(fs::file_size(folder / "mod" / c.file) > 1000);
        }
        CHECK(read_png(read_file(folder / "mod" / vortex.icon)).width == 32);
        for (const EffectPicture& p : vortex.pictures) CHECK(p.valid());
        std::printf("%s\n", vortex.description.c_str());
        const agents_of_doom::Assets agents = agents_of_doom::rac3_assets(real, folder / "mod", say);
        for (const agents_of_doom::Sound& c : agents.sounds) {
            for (const std::string& f : c.files) {
                std::printf("%s: %zu bytes\n", f.c_str(), static_cast<std::size_t>(fs::file_size(folder / "mod" / f)));
                CHECK(fs::file_size(folder / "mod" / f) > 1000);
            }
        }
        CHECK(read_png(read_file(folder / "mod" / agents.icon)).width == 32);
        for (const EffectPicture& p : agents.pictures) CHECK(p.valid());
        std::printf("%s\n", agents.description.c_str());
        if (agents.moves) {
            for (const agents_of_doom::Shape& b : agents.agents) CHECK(fs::file_size(folder / "mod" / b.mesh) > 10000);
            for (const auto& clip : agents.parts) {
                std::printf("%zu places of each part\n", clip[0].size());
                for (const auto& places : clip) {
                    CHECK(!places.empty());
                    for (const Vec& at : places) CHECK(length(at) < 2.5f);  // the flip goes 2.1 up
                }
            }
        }
        const flux_rifle::Assets flux = flux_rifle::rac3_assets(real, folder / "mod", say);
        for (const flux_rifle::Clip& c : flux.noises) {
            for (const std::string& f : c.files) {
                std::printf("%s: %zu bytes\n", f.c_str(), static_cast<std::size_t>(fs::file_size(folder / "mod" / f)));
                CHECK(fs::file_size(folder / "mod" / f) > 1000);
            }
        }
        CHECK(flux.noises[0].files.size() == 5 && read_png(read_file(folder / "mod" / flux.icon)).width == 32);
        for (const EffectPicture& p : flux.pictures) CHECK(p.valid());
        CHECK(flux.lenses[0].width == 128 && flux.lenses[1].width == 64);
        std::printf("%s\n%f %f %f\n", flux.description.c_str(), static_cast<double>(flux.guns[0].unfold), static_cast<double>(flux.guns[0].rest), static_cast<double>(flux.guns[0].kick));
        const holo_shield::Assets holo = holo_shield::rac3_assets(real, folder / "mod", say);
        for (const holo_shield::Sound& c : holo.sounds) {
            for (const std::string& f : c.files) {
                std::printf("%s: %zu bytes\n", f.c_str(), static_cast<std::size_t>(fs::file_size(folder / "mod" / f)));
                CHECK(fs::file_size(folder / "mod" / f) > 1000);
            }
        }
        CHECK(read_png(read_file(folder / "mod" / holo.icon)).width == 32 && holo.pictures.size() == holo_shield::kArts);
        for (const EffectPicture& p : holo.pictures) CHECK(p.valid());
        std::printf("%s\n", holo.description.c_str());
        const qwack_o_ray::Assets qwack = qwack_o_ray::rac3_assets(real, folder / "mod", say);
        for (const qwack_o_ray::Sound& c : qwack.sounds) {
            std::printf("%s: %zu bytes\n", c.file.c_str(), static_cast<std::size_t>(fs::file_size(folder / "mod" / c.file)));
            CHECK(fs::file_size(folder / "mod" / c.file) > 1000);
        }
        CHECK(read_png(read_file(folder / "mod" / qwack.icon)).width == 32 && qwack.pictures.size() == qwack_o_ray::kArts);
        for (const EffectPicture& p : qwack.pictures) CHECK(p.valid());
        CHECK(qwack.ducks[3].moves && qwack.points[1][14].size() > 80 && qwack.points[3][14].size() > 9);
        std::printf("%s\n%f %f %f\n", qwack.description.c_str(), static_cast<double>(qwack.guns[0].unfold), static_cast<double>(qwack.guns[0].rest), static_cast<double>(qwack.guns[0].shines));
        const nitro_launcher::Assets nitro = nitro_launcher::rac3_assets(real, folder / "mod", say);
        for (const nitro_launcher::Clip& c : nitro.noises) CHECK(fs::file_size(folder / "mod" / c.file) > 1000);
        CHECK(read_png(read_file(folder / "mod" / nitro.icon)).width == 32 && nitro.menu_pictures[3] != nitro.menu_pictures[0]);
        std::printf("%s\n", nitro.description.c_str());
        std::size_t room = 0;
        for (const EffectPicture& p : nitro.pictures) {
            CHECK(p.valid());
            room += p.palette.size() + p.pixels.size();
        }
        std::printf("the Nitro Launcher's pictures: %zu bytes\n", room);
        for (const nitro_launcher::Gun& g : nitro.guns) {
            CHECK(!g.model.empty());
            std::printf("%s: glow %s, %.3f, %.3f and %.3f seconds\n", g.model.c_str(), g.glow.empty() ? "none" : g.glow.c_str(),
                        static_cast<double>(g.unfold), static_cast<double>(g.rest), static_cast<double>(g.kick));
        }
        for (const rift_inducer::Gun& g : rift.guns) {
            std::printf("%s: %.3f and %.3f seconds\n", g.model.c_str(), static_cast<double>(g.unfold), static_cast<double>(g.recoil));
        }
    }
    fs::remove_all(folder);
    return report();
}
