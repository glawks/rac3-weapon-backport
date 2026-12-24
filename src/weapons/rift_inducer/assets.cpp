// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/rift_inducer/assets.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <stdexcept>
#include <utility>

#include "shared/gltf.hpp"
#include "shared/picture.hpp"
#include "shared/rac3_data.hpp"
#include "weapons/rift_inducer/pictures.hpp"

namespace rac3::rift_inducer {

namespace fs = std::filesystem;

namespace {
// In the mod's folder. The number goes up when what is made there changes.
const std::string kMade = "rac3/rift-inducer-3/";
constexpr float kGunScale = 0.0420954f, kLastGunScale = 0.0497331f;  // class 7271's, and 6250's, which V5 has
constexpr int kGun = 7271, kLastGun = 6250, kShotClass = 6251;
constexpr float kSteadyGlow = GunGlow::kRest / 128.0f;
constexpr int kIcon = 60078, kName = 193, kDescription = 2770;  // the weapon table's row 95

struct Recipe {
    Noise noise;
    const char* name;
    const char* own;         // this mod's, for players without RAC3
    int gun;                 // whose bank it is in. 0 for the level's
    int moby_class, number;  // of the sound
    int volume;              // of 1024
    float range;
    int pitch = 0;           // in 128ths of a semitone
    bool loops = false;
};
// func_L01_003739C0 and rift_update play these. Volumes and ranges are from the classes' own lists of sounds.
constexpr Recipe kRecipes[] = {
    {Noise::Shot, "shot", "rift_shot", kGun, kGun, 1, 1843, 35.0f},
    {Noise::LastShot, "shot_v5", "rift_shot", kLastGun, kLastGun, 1, 1843, 35.0f},
    {Noise::Empty, "empty", "empty", kGun, kGun, 5, 1638, 25.0f, 381},
    {Noise::LastEmpty, "empty_v5", "empty", kLastGun, kLastGun, 5, 1638, 35.0f, 381},
    {Noise::Open, "open", "rift_open", 0, kShotClass, 0, 1331, 40.0f, 0, true},
    {Noise::Swallow, "swallow", "rift_swallow", 0, kShotClass, 2, 1126, 50.0f},
    {Noise::Close, "close", "rift_close", 0, kShotClass, 1, 1740, 45.0f},
};

// Runs `make` unless it has been done before in this folder.
void once(const fs::path& folder, const std::string& part, const std::function<void()>& make) {
    const fs::path done = folder / fs::u8path(kMade + part + ".done");
    if (fs::exists(done)) return;
    make();
    write_file(done, {});
}

// The seconds of movement `clip` of a model: the latest time any of its parts has a place for.
float clip_seconds(const Bytes& glb, std::size_t clip) {
    std::uint32_t size = 0;
    if (glb.size() < 20) throw std::runtime_error("a model that ends too early");
    std::memcpy(&size, glb.data() + 12, sizeof size);
    if (glb.size() - 20 < size) throw std::runtime_error("a model that ends too early");
    const Json doc = Json::parse(std::string(glb.begin() + 20, glb.begin() + 20 + static_cast<std::ptrdiff_t>(size)));
    const Json* const clips = doc.find("animations");
    if (clips == nullptr || clips->size() <= clip) return 0.0f;
    float longest = 0.0f;
    const Json& samplers = clips->at(clip).at("samplers");
    for (std::size_t i = 0; i < samplers.size(); ++i) {
        const Json& times = doc.at("accessors").at(samplers.at(i).at("input").whole());
        if (const Json* const most = times.find("max")) longest = std::max(longest, std::strtof(most->at(std::size_t{0}).plain.c_str(), nullptr));
    }
    return longest;
}
}  // namespace

Assets own_assets() {
    Assets a;
    a.pictures = own_pictures();
    a.guns.resize(kLevels);
    a.icon = "assets/rift_inducer_icon.png";
    a.menu_pictures.assign(kLevels, "assets/rift_inducer_picture.png");
    for (const Recipe& r : kRecipes) a.noises[static_cast<std::size_t>(r.noise)] = {std::string("assets/") + r.own + ".wav", r.range};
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
    part("Rift Inducer effects", [&] {
        const auto file = [&](int number) { return folder / fs::u8path(kMade + "effect_" + std::to_string(number) + ".bin"); };
        once(folder, "effects", [&] {
            const Rac3Level rac3(level);
            for (const int number : kArtNumbers) write_file(file(number), rac3.effect(number).file());
        });
        std::vector<EffectPicture> all;
        for (const int number : kArtNumbers) all.push_back(EffectPicture::from_file(read_file(file(number))));
        a.pictures = std::move(all);
    });

    // The gun of each level: its class, and from V2 on the parts func_L01_003739C0 adds (+0x7C, a bit
    // for each: 4, 6 and 7 by the RY3NO's order). OpenRAC exports them as classes 100000 + 16 times the gun's.
    const auto gun = [&](const char* name, std::size_t from, std::size_t to, float scale, const std::vector<int>& classes) {
        part(name, [&] {
            const std::string mobys = "level_01/mobys/";
            const auto file = [&](std::size_t at, const char* what) {
                return kMade + "models/" + mobys + "rift_v" + std::to_string(at + 1) + what + ".glb";
            };
            once(folder, name, [&] {
                std::vector<Model> pieces;
                for (const int c : classes) {
                    pieces.emplace_back(read_file(copy_model(data, mobys + "moby_" + std::to_string(c) + ".glb", folder / fs::u8path(kMade + "models"))));
                }
                Model whole = pieces.front();
                for (std::size_t at = from; at < to; ++at) {
                    if (at > from) whole.add(pieces[at - from]);
                    Model steady = whole;
                    steady.light(kSteadyGlow);
                    write_file(folder / fs::u8path(file(at, "")), steady.glb());
                    // In the hand the glow is a model of its own, whose tint is its colour.
                    Model body = whole, glow = whole;
                    body.light(Model::kBrightest), glow.light(Model::kBrightest);
                    if (!body.keep(false) || !glow.keep(true)) throw std::runtime_error("RAC3's gun has no glow of its own");
                    write_file(folder / fs::u8path(file(at, "_body")), body.glb());
                    write_file(folder / fs::u8path(file(at, "_glow")), glow.glb());
                }
            });
            for (std::size_t at = from; at < to; ++at) {
                const Bytes model = read_file(folder / fs::u8path(file(at, "_body")));
                a.guns[at] = {file(at, "_body"), file(at, "_glow"), file(at, ""), scale, clip_seconds(model, 0), clip_seconds(model, 2)};
            }
        });
    };
    gun("Rift Inducer gun", 0, kLevels - 1, kGunScale, {kGun, 216336, 216337, 216338});
    gun("Rift Ripper gun", kLevels - 1, kLevels, kLastGunScale, {kLastGun});

    const auto picture = [&](const char* name, std::size_t from, std::size_t to) {
        part(name, [&] {
            if (a.guns[from].whole.empty()) throw std::runtime_error("there is no gun of RAC3's to draw");
            const auto file = [](std::size_t at) { return kMade + "picture_v" + std::to_string(at + 1) + ".png"; };
            once(folder, name, [&] {
                // From its left and a little above and ahead. The barrel is at -y and its top at +x.
                const Vec right = unit({0.12f, 0.86f, 0.5f}), ahead = unit(cross(right, {1.0f, 0.0f, 0.0f}) + Vec{0.3f, 0.0f, 0.0f});
                const Vec up = unit(cross(ahead, right));
                for (std::size_t at = from; at < to; ++at) {
                    const Picture p = draw_model(folder / fs::u8path(a.guns[at].whole), {right, up}, 768, 512);
                    write_file(folder / fs::u8path(file(at)), png(p.rgba, static_cast<int>(p.width), static_cast<int>(p.height)));
                }
            });
            for (std::size_t at = from; at < to; ++at) a.menu_pictures[at] = file(at);
        });
    };
    picture("Rift Inducer pictures", 0, kLevels - 1);
    picture("Rift Ripper picture", kLevels - 1, kLevels);

    part("Rift Inducer icon", [&] {
        const std::string file = kMade + "icon.png";
        once(folder, "icon", [&] { write_file(folder / fs::u8path(file), Rac3Level(level).icon(kIcon)); });
        a.icon = file;
    });

    part("Rift Inducer description", [&] {
        const fs::path file = folder / fs::u8path(kMade + "description.txt");
        once(folder, "description", [&] {
            const Rac3Level rac3(level);
            if (rac3.text(kName) != "Rift Inducer") throw std::runtime_error("this disc has its texts in another order");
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

    part("Rift Inducer sounds", [&] {
        const auto file = [](const Recipe& r) { return kMade + r.name + ".wav"; };
        once(folder, "sounds", [&] {
            const Rac3Level rac3(level);
            const SoundBank common = rac3.sounds();
            for (const Recipe& r : kRecipes) {
                const SoundBank bank = r.gun != 0 ? gun_sounds(lumps, r.gun) : common;
                const std::size_t sound = r.gun != 0 ? static_cast<std::size_t>(r.number) : rac3.sound_of(r.moby_class, r.number);
                write_file(folder / fs::u8path(file(r)),
                           r.loops ? bank.loop(sound, r.volume, r.pitch, 1) : bank.wav(sound, r.volume, r.pitch, 1));
            }
        });
        for (const Recipe& r : kRecipes) a.noises[static_cast<std::size_t>(r.noise)].file = file(r);
    });
    return a;
}

}  // namespace rac3::rift_inducer
