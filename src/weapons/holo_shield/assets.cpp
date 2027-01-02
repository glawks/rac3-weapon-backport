// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/holo_shield/assets.hpp"

#include <algorithm>
#include <cstdint>
#include <exception>
#include <stdexcept>
#include <utility>

#include "shared/gltf.hpp"
#include "shared/picture.hpp"
#include "shared/rac3_data.hpp"
#include "weapons/holo_shield/balance.hpp"
#include "weapons/holo_shield/pictures.hpp"
#include "weapons/holo_shield/size.hpp"

namespace rac3::holo_shield {

namespace fs = std::filesystem;

namespace {
// In the mod's folder. The number goes up when what is made there changes.
const std::string kMade = "rac3/holo_shield-1/";
constexpr int kGlove = 6248, kLastGlove = 7269, kShield = 6253;
// What V2, V3 and V4 add to the glove: bits of its class's moving parts, which OpenRAC exports as classes 100000 + 16
// times the glove's.
constexpr std::array<int, 3> kParts = {199968, 199969, 199970};
constexpr int kIcon = 60092, kName = 195, kDescription = 2768;

struct Recipe {
    Clip clip;
    const char* name;
    const char* own;  // this mod's, for players without RAC3
    int moby_class;
    int number;       // of the class's sound
    int volume;       // of 1024
    float range;
    std::vector<int> pitches = {0};  // in 128ths of a semitone
    bool loops = false;
};
// Volumes, ranges and pitches are the classes' own. RAC3 picks some pitches at random from a range: three from it.
const std::vector<Recipe>& recipes() {
    static const std::vector<Recipe> all = {
        {Clip::Empty, "empty", "empty", kGlove, 1, 1228, 35.0f},
        {Clip::Throw, "throw", "holo_throw", kGlove, 2, 1126, 35.0f},
        {Clip::Refused, "refused", "holo_refused", kGlove, 3, 1024, 35.0f},
        {Clip::Unfold, "unfold", "holo_unfold", kShield, 2, 921, 25.0f, {-762}},
        {Clip::Hit, "hit", "holo_hit", kShield, 1, 1024, 25.0f},
        {Clip::Hum, "hum", "holo_hum", kShield, 0, 1228, 23.0f, {0}, true},
    };
    return all;
}

// Runs `make` unless it has been done before in this folder.
void once(const fs::path& folder, const std::string& part, const std::function<void()>& make) {
    const fs::path done = folder / fs::u8path(kMade + part + ".done");
    if (fs::exists(done)) return;
    make();
    write_file(done, {});
}

std::string model_of(int moby_class) { return "level_01/mobys/moby_" + std::to_string(moby_class) + ".glb"; }
}  // namespace

Assets own_assets() {
    Assets a;
    a.pictures = own_pictures();
    a.gloves.fill({"assets/holo_glove.glb", 1.0f});
    a.shield = {"assets/holo_shield.glb", 1.0f};
    a.icon = "assets/holo_shield_icon.png";
    a.menu_pictures.assign(kLevels, "assets/holo_shield_picture.png");
    for (const Recipe& r : recipes()) a.sounds[static_cast<std::size_t>(r.clip)] = {{std::string("assets/") + r.own + ".wav"}, r.range};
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

    // All or none: they are made for each other.
    part("Holo Shield Glove effects", [&] {
        const auto file = [&](const std::string& name) { return folder / fs::u8path(kMade + name + ".bin"); };
        const auto name = [](std::size_t art) { return (art < kFirstParticle ? "effect_" : "particle_") + std::to_string(kArtNumbers[art]); };
        const auto wall = [](std::size_t i) { return "wall_" + std::to_string(i); };
        constexpr std::size_t kWalls = kArts - kFirstWall;
        once(folder, "effects", [&] {
            const Rac3Level rac3(level);
            for (std::size_t i = 0; i < kFirstWall; ++i) {
                write_file(file(name(i)), (i < kFirstParticle ? rac3.effect(kArtNumbers[i]) : rac3.particle(kArtNumbers[i])).file());
            }
            const std::vector<EffectPicture> made = walls(rac3.effect(kOldMask), rac3.effect(kOldLight), rac3.effect(kNewBoth));
            for (std::size_t i = 0; i < kWalls; ++i) write_file(file(wall(i)), made.at(i).file());
        });
        std::vector<EffectPicture> all;
        for (std::size_t i = 0; i < kFirstWall; ++i) all.push_back(EffectPicture::from_file(read_file(file(name(i)))));
        for (std::size_t i = 0; i < kWalls; ++i) all.push_back(EffectPicture::from_file(read_file(file(wall(i)))));
        a.pictures = std::move(all);
    });

    const auto model = [&](int moby_class) { return Model(read_file(copy_model(data, model_of(moby_class), folder / fs::u8path(kMade + "models")))); };
    const auto made = [&](const std::string& name) { return kMade + "models/level_01/mobys/" + name + ".glb"; };

    const auto glove = [&](std::size_t at) { return made("holo_glove_v" + std::to_string(at + 1)); };
    part("Holo Shield Glove model", [&] {
        once(folder, "glove", [&] {
            const auto save = [&](Model lit, std::size_t at) {
                lit.light(1.0f);
                write_file(folder / fs::u8path(glove(at)), lit.glb());
            };
            Model whole = model(kGlove);
            save(whole, 0);
            for (std::size_t i = 0; i < kParts.size(); ++i) {
                whole.add(model(kParts[i]));
                save(whole, i + 1);
            }
            save(model(kLastGlove), kLevels - 1);
        });
        for (std::size_t at = 0; at < kLevels; ++at) a.gloves[at] = {glove(at), kGloveScale};
    });

    part("Holo Shield", [&] {
        once(folder, "shield", [&] {
            Model whole = model(kShield);
            whole.light(1.0f);
            write_file(folder / fs::u8path(made("holo_shield")), whole.glb());
        });
        a.shield = {made("holo_shield"), kModelScale};
    });

    part("Holo Shield Glove pictures", [&] {
        if (a.gloves.front().mesh.rfind(kMade, 0) != 0) throw std::runtime_error("there is no glove of RAC3's to draw");
        const auto file = [](std::size_t at) { return kMade + "picture_v" + std::to_string(at + 1) + ".png"; };
        once(folder, "pictures", [&] {
            // From its left and a little above and ahead. The fingers are at -y and its top at +z.
            const Vec right = unit({0.45f, 0.9f, 0.0f}), up = unit({-0.45f, 0.22f, 0.9f});
            for (std::size_t at = 0; at < kLevels; ++at) {
                const Picture p = draw_model(folder / fs::u8path(a.gloves[at].mesh), {right, unit(up - right * dot(up, right))}, 768, 512);
                write_file(folder / fs::u8path(file(at)), png(p.rgba, static_cast<int>(p.width), static_cast<int>(p.height)));
            }
        });
        for (std::size_t at = 0; at < kLevels; ++at) a.menu_pictures[at] = file(at);
    });

    part("Holo Shield Glove icon", [&] {
        const std::string file = kMade + "icon.png";
        once(folder, "icon", [&] { write_file(folder / fs::u8path(file), Rac3Level(level).icon(kIcon)); });
        a.icon = file;
    });

    part("Holo Shield Glove description", [&] {
        const fs::path file = folder / fs::u8path(kMade + "description.txt");
        once(folder, "description", [&] {
            const Rac3Level rac3(level);
            if (rac3.text(kName) != "Holo Shield Glove") throw std::runtime_error("this disc has its texts in another order");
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

    part("Holo Shield Glove sounds", [&] {
        const auto file = [](const Recipe& r, std::size_t pitch) { return kMade + r.name + (pitch == 0 ? "" : std::to_string(pitch + 1)) + ".wav"; };
        once(folder, "sounds", [&] {
            const SoundBank worn = gun_sounds(lumps, kGlove);
            const Rac3Level rac3(level);
            const SoundBank common = rac3.sounds();
            for (const Recipe& r : recipes()) {
                const bool held = r.moby_class == kGlove;
                const SoundBank& bank = held ? worn : common;
                const std::size_t sound = held ? static_cast<std::size_t>(r.number) : rac3.sound_of(r.moby_class, r.number);
                for (std::size_t i = 0; i < r.pitches.size(); ++i) {
                    write_file(folder / fs::u8path(file(r, i)), r.loops ? bank.loop(sound, r.volume, r.pitches[i], 1) : bank.wav(sound, r.volume, r.pitches[i], 1));
                }
            }
        });
        for (const Recipe& r : recipes()) {
            std::vector<std::string>& files = a.sounds[static_cast<std::size_t>(r.clip)].files;
            files.clear();
            for (std::size_t i = 0; i < r.pitches.size(); ++i) files.push_back(file(r, i));
        }
    });
    return a;
}

}  // namespace rac3::holo_shield
