// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/ry3no/assets.hpp"

#include <algorithm>
#include <exception>
#include <stdexcept>

#include "shared/gltf.hpp"
#include "shared/picture.hpp"
#include "shared/rac3_data.hpp"
#include "weapons/ry3no/balance.hpp"

namespace rac3::ry3no {

namespace fs = std::filesystem;

namespace {
// In the mod's folder. The number goes up when what is made there changes.
const std::string kMade = "rac3/ry3no-5/";
// Class 6257's scale, and class 7649's, which V5 has.
constexpr float kGunScale = 0.0494892f, kLastGunScale = 0.0570947f, kSteadyGlow = GunGlow::kRest / 128.0f;
constexpr int kIcon = 60012, kName = 192, kDescription = 2772;  // the weapon table's row 151
constexpr float kRibbonHalf = 0.2125f;  // func_L01_003DE510: a quarter of 0.85

struct Recipe {
    Noise noise;
    const char* name;
    int gun;                  // whose bank it is in. 0 for the level's
    int moby_class, number;   // of the sound
    int volume;               // of 1024
    int takes;                // how many versions: RAC3 picks volumes, delays and pitches at random
    float range;
    int pitch = 0;            // in 128ths of a semitone
};
// func_L01_00381720 and ryno_missile_update play these. Volumes and ranges are from the classes' own
// lists of sounds.
constexpr Recipe kRecipes[] = {
    {Noise::FirstLaunch, "launch1", 6257, 6257, 1, 819, 3, 35.0f},
    {Noise::LaterLaunch, "launch2", 6257, 6257, 3, 1433, 3, 35.0f},
    {Noise::FirstBlast, "blast", 0, 6259, 0, 1433, 3, 75.0f},
    {Noise::Charge, "charge", 0, 500, 1, 1843, 1, 64.0f},
    {Noise::Strike, "strike", 0, 500, 2, 1024, 2, 75.0f},
    {Noise::Empty, "empty", 6257, 6257, 2, 1228, 1, 35.0f, 381},
};

// Runs `make` unless it has been done before in this folder.
void once(const fs::path& folder, const std::string& part, const std::function<void()>& make) {
    const fs::path done = folder / fs::u8path(kMade + part + ".done");
    if (fs::exists(done)) return;
    make();
    write_file(done, {});
}
}  // namespace

Assets own_assets() {
    Assets a;
    for (std::size_t level = 0; level < kLevels; ++level) {
        const bool first = level == 0;
        a.missiles.push_back({"assets/missile.glb", 1.0f, first ? "assets/glow_blue.glb" : "assets/glow_orange.glb",
                              first ? 0.4f : 0.1f, first ? "" : "assets/ribbon.glb", first ? 0.0f : kRibbonHalf});
        const bool last = level + 1 == kLevels;
        a.guns.push_back({"", last ? kLastGunScale : kGunScale, last ? 11.0f / 30.0f : 8.0f / 30.0f, last ? 0.3f : 8.0f / 30.0f, "", ""});
    }
    a.ray = "assets/ray.glb";
    a.icon = "assets/ry3no_icon.png";
    a.pictures.assign(kLevels, "assets/ry3no_picture.png");
    for (const Recipe& r : kRecipes) {
        a.noises[static_cast<std::size_t>(r.noise)] = {{std::string("assets/") + r.name + ".wav"}, r.range};
    }
    return a;
}

Assets rac3_assets(const fs::path& data, const fs::path& folder, const std::function<void(const std::string&)>& say) {
    Assets a = own_assets();
    const auto part = [&](const std::string& name, const std::function<void()>& use) {
        try {
            use();
            say(name + ": RAC3's own");
        } catch (const std::exception& e) {
            say(name + ": this mod's own, as " + e.what());
        }
    };
    const fs::path lumps = data / "iso_data" / "rac3" / "lumps", level = lumps / "levels" / "01" / "level.bin";

    part("RY3NO glow, ribbon and rays", [&] {
        // This mod's meshes beside RAC3's pictures, under the names the meshes ask for.
        const char* const meshes[] = {"glow_blue.glb", "glow_orange.glb", "ribbon.glb", "ray.glb"};
        once(folder, "pictures", [&] {
            const Rac3Level rac3(level);
            write_file(folder / fs::u8path(kMade + "glow.png"), rac3.effect_picture(44));
            write_file(folder / fs::u8path(kMade + "band.png"), rac3.effect_picture(43));
            write_file(folder / fs::u8path(kMade + "streak.png"), rac3.effect_picture(14));
            for (const char* mesh : meshes) {
                write_file(folder / fs::u8path(kMade + mesh), read_file(folder / "assets" / mesh));
            }
        });
        const auto moved = [](std::string& mesh) {
            if (!mesh.empty()) mesh.replace(0, std::string("assets/").size(), kMade);
        };
        for (MissileStyle& s : a.missiles) moved(s.glow), moved(s.ribbon);
        moved(a.ray);
    });

    const auto missile = [&](const char* name, const std::string& model, float scale, std::size_t from, std::size_t to) {
        part(name, [&] {
            once(folder, name, [&] { copy_model(data, model, folder / fs::u8path(kMade + "models")); });
            for (std::size_t i = from; i < to; ++i) {
                a.missiles[i].body = kMade + "models/" + model;
                a.missiles[i].body_scale = scale;
            }
        });
    };
    // The scale of each class in the level's data. From V2 on RAC3 draws them at 2.5 times that.
    missile("RY3NO V1 missile", "level_01/mobys/moby_6259.glb", 0.0773091f, 0, 1);
    missile("RY3NO V2 missile", "level_01/mobys/moby_7630.glb", 0.0019835f * 2.5f, 1, kLevels);

    // The gun of each level: its class, and from V2 on the parts ryno_update adds (+0x7C, a bit for
    // each: 4, 6 and 7). OpenRAC exports a class's parts as classes 100000 + 16 times its number.
    const auto gun = [&](const char* name, std::size_t from, std::size_t to, const std::vector<int>& classes) {
        part(name, [&] {
            const std::string mobys = "level_01/mobys/";
            const auto file = [&](std::size_t level, const char* what) {
                return kMade + "models/" + mobys + "ry3no_v" + std::to_string(level + 1) + what + ".glb";
            };
            once(folder, name, [&] {
                std::vector<Model> pieces;
                for (int c : classes) {
                    pieces.emplace_back(read_file(copy_model(data, mobys + "moby_" + std::to_string(c) + ".glb", folder / fs::u8path(kMade + "models"))));
                }
                Model whole = pieces.front();
                for (std::size_t level = from; level < to; ++level) {
                    if (level > from) whole.add(pieces[level - from]);
                    Model steady = whole, body = whole, glow = whole;
                    steady.light(kSteadyGlow);
                    write_file(folder / fs::u8path(file(level, "")), steady.glb());
                    // In the hand the glow is a model of its own, whose tint is its colour.
                    body.light(Model::kBrightest), glow.light(Model::kBrightest);
                    if (!body.keep(false) || !glow.keep(true)) throw std::runtime_error("a gun of RAC3's does not glow");
                    write_file(folder / fs::u8path(file(level, "_body")), body.glb());
                    write_file(folder / fs::u8path(file(level, "_glow")), glow.glb());
                }
            });
            for (std::size_t level = from; level < to; ++level) {
                Gun& g = a.guns[level];
                g.model = file(level, "_body"), g.glow = file(level, "_glow"), g.whole = file(level, "");
            }
        });
    };
    gun("RY3NO gun", 0, kLevels - 1, {6257, 200114, 200113, 200112});
    gun("RYNOCIRATOR gun", kLevels - 1, kLevels, {7649});

    const auto picture = [&](const char* name, std::size_t from, std::size_t to) {
        part(name, [&] {
            if (a.guns[from].whole.empty()) throw std::runtime_error("there is no gun of RAC3's to draw");
            const auto file = [](std::size_t level) { return kMade + "picture_v" + std::to_string(level + 1) + ".png"; };
            once(folder, name, [&] {
                // From its left and a little above and ahead. The barrel is at -y and its top at +x.
                const Vec right = unit({0.12f, 0.86f, 0.5f}), ahead = unit(cross(right, {1.0f, 0.0f, 0.0f}) + Vec{0.3f, 0.0f, 0.0f});
                const Vec up = unit(cross(ahead, right));
                for (std::size_t level = from; level < to; ++level) {
                    const Picture p = draw_model(folder / fs::u8path(a.guns[level].whole), {right, up}, 768, 512);
                    write_file(folder / fs::u8path(file(level)), png(p.rgba, static_cast<int>(p.width), static_cast<int>(p.height)));
                }
            });
            for (std::size_t level = from; level < to; ++level) a.pictures[level] = file(level);
        });
    };
    picture("RY3NO pictures", 0, kLevels - 1);
    picture("RYNOCIRATOR picture", kLevels - 1, kLevels);

    part("RY3NO icon", [&] {
        const std::string file = kMade + "icon.png";
        once(folder, "icon", [&] { write_file(folder / fs::u8path(file), Rac3Level(level).icon(kIcon)); });
        a.icon = file;
    });

    part("RY3NO description", [&] {
        const fs::path file = folder / fs::u8path(kMade + "description.txt");
        once(folder, "description", [&] {
            const Rac3Level rac3(level);
            if (rac3.text(kName) != "RY3NO") throw std::runtime_error("this disc has its texts in another order");
            std::string text = rac3.text(kDescription);
            while (!text.empty() && text.back() == ' ') text.pop_back();
            // What the framework takes.
            if (text.empty() || text.size() > 240 || std::any_of(text.begin(), text.end(), [](char c) { return c < ' ' || c > '~'; })) {
                throw std::runtime_error("this disc's text has letters RAC2's vendor cannot show");
            }
            write_file(file, Bytes(text.begin(), text.end()));
        });
        const Bytes text = read_file(file);
        a.description.assign(text.begin(), text.end());
    });

    part("RY3NO sounds", [&] {
        const auto file = [](const Recipe& r, int take) { return kMade + r.name + "_" + std::to_string(take) + ".wav"; };
        once(folder, "sounds", [&] {
            const Rac3Level rac3(level);
            const SoundBank common = rac3.sounds();
            for (const Recipe& r : kRecipes) {
                const SoundBank bank = r.gun != 0 ? gun_sounds(lumps, r.gun) : common;
                const std::size_t sound =
                    r.gun != 0 ? static_cast<std::size_t>(r.number) : rac3.sound_of(r.moby_class, r.number);
                for (int take = 0; take < r.takes; ++take) {
                    write_file(folder / fs::u8path(file(r, take)),
                               bank.wav(sound, r.volume, r.pitch, static_cast<std::uint32_t>(take) * 977 + 1));
                }
            }
        });
        for (const Recipe& r : kRecipes) {
            std::vector<std::string>& files = a.noises[static_cast<std::size_t>(r.noise)].files;
            files.clear();
            for (int take = 0; take < r.takes; ++take) files.push_back(file(r, take));
        }
    });
    return a;
}

}  // namespace rac3::ry3no
