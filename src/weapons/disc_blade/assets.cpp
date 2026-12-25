// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/disc_blade/assets.hpp"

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
#include "weapons/disc_blade/balance.hpp"
#include "weapons/disc_blade/pictures.hpp"

namespace rac3::disc_blade {

namespace fs = std::filesystem;

namespace {
// In the mod's folder. The number goes up when what is made there changes.
const std::string kMade = "rac3/disc-blade-1/";
constexpr int kGuns[] = {6246, 7236}, kDisc = 6247;
// approximation: the guns' own scales are in their class's header (+0x24) and not read yet. RAC3's four guns
// read so far have 0.042 to 0.057.
constexpr float kGunScale = 0.047f;
constexpr float kSteadyGlow = 120.0f / 128.0f;  // as RAC3's other guns have at rest

struct Recipe {
    Noise noise;
    const char* name;
    const char* own;  // this mod's, for players without RAC3
    int gun;          // which gun's bank it is in: 0 for the first four levels', 1 for V5's. -1 for the level's
    int number;       // of the sound
    int volume;       // of 1024
    float range;
    bool loops = false;
};
// disc_blade_update and blade_disc_update play these. approximation: volumes and ranges are the Rift Inducer's
// and the RY3NO's for the like, as these classes' own are not read yet.
constexpr Recipe kRecipes[] = {
    {Noise::Shot, "shot", "disc_shot", 0, 1, 1843, 35.0f},
    {Noise::LastShot, "shot_v5", "disc_shot", 1, 1, 1843, 35.0f},
    {Noise::Empty, "empty", "empty", 0, 2, 1638, 25.0f},
    {Noise::LastEmpty, "empty_v5", "empty", 1, 2, 1638, 25.0f},
    {Noise::Hum, "hum", "disc_hum", -1, 0, 1024, 30.0f, true},
    {Noise::Bounce, "bounce", "disc_bounce", -1, 1, 1433, 45.0f},
    {Noise::Hit, "hit", "disc_hit", -1, 3, 1433, 45.0f},
    {Noise::Burst, "burst", "blast", -1, 4, 1433, 45.0f},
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

std::string model_of(int moby_class) { return "level_01/mobys/moby_" + std::to_string(moby_class) + ".glb"; }

// Which of the two guns has the parts V2 to V4 add: V5's has none. OpenRAC exports them as classes 100000 + 16
// times the gun's.
std::size_t first_gun(const fs::path& data) {
    std::error_code ignored;
    for (std::size_t i = 0; i < 2; ++i) {
        for (const fs::directory_entry& version : fs::directory_iterator(data / "port", ignored)) {
            if (fs::exists(version.path() / fs::u8path(model_of(100000 + 16 * kGuns[i])), ignored)) return i;
        }
    }
    throw std::runtime_error("there are no parts of the gun's for V2 to V4");
}
}  // namespace

Assets own_assets() {
    Assets a;
    a.pictures = own_pictures();
    a.guns.resize(kLevels);
    a.icon = "assets/disc_blade_icon.png";
    a.menu_pictures.assign(kLevels, "assets/disc_blade_picture.png");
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
    part("Disc Blade Gun effects", [&] {
        const auto file = [&](int number) { return folder / fs::u8path(kMade + "effect_" + std::to_string(number) + ".bin"); };
        once(folder, "effects", [&] {
            const Rac3Level rac3(level);
            for (const int number : kArtNumbers) write_file(file(number), rac3.effect(number).file());
        });
        std::vector<EffectPicture> all;
        for (const int number : kArtNumbers) all.push_back(EffectPicture::from_file(read_file(file(number))));
        a.pictures = std::move(all);
    });

    part("Disc Blade Gun disc", [&] {
        const std::string file = kMade + "models/level_01/mobys/disc.glb";
        once(folder, "disc", [&] {
            Model disc(read_file(copy_model(data, model_of(kDisc), folder / fs::u8path(kMade + "models"))));
            disc.light(1.0f);
            write_file(folder / fs::u8path(file), disc.glb());
        });
        a.disc = {file, 1.0f};
    });

    // V2 to V4 add a part each (disc_blade_update's bangles, +0x7C).
    const auto gun = [&](const char* name, std::size_t from, std::size_t to, bool with_parts) {
        part(name, [&] {
            const auto file = [&](std::size_t at) { return kMade + "models/level_01/mobys/disc_v" + std::to_string(at + 1) + ".glb"; };
            once(folder, name, [&] {
                const std::size_t first = first_gun(data);
                const int body = kGuns[with_parts ? first : 1 - first];
                std::vector<int> classes = {body};
                for (int i = 0; with_parts && i < 3; ++i) classes.push_back(100000 + 16 * body + i);
                std::vector<Model> pieces;
                for (const int c : classes) {
                    pieces.emplace_back(read_file(copy_model(data, model_of(c), folder / fs::u8path(kMade + "models"))));
                }
                Model whole = pieces.front();
                for (std::size_t at = from; at < to; ++at) {
                    if (at > from) whole.add(pieces[at - from]);
                    Model lit = whole;
                    lit.light(kSteadyGlow);
                    write_file(folder / fs::u8path(file(at)), lit.glb());
                }
            });
            for (std::size_t at = from; at < to; ++at) {
                const Bytes model = read_file(folder / fs::u8path(file(at)));
                a.guns[at] = {file(at), kGunScale, clip_seconds(model, 0), clip_seconds(model, 2)};
            }
        });
    };
    gun("Disc Blade Gun gun", 0, kLevels - 1, true);
    gun("Multi-Disc Gun gun", kLevels - 1, kLevels, false);

    const auto picture = [&](const char* name, std::size_t from, std::size_t to) {
        part(name, [&] {
            if (a.guns[from].model.empty()) throw std::runtime_error("there is no gun of RAC3's to draw");
            const auto file = [](std::size_t at) { return kMade + "picture_v" + std::to_string(at + 1) + ".png"; };
            once(folder, name, [&] {
                // From its left and a little above and ahead. The barrel is at -y and its top at +x.
                const Vec right = unit({0.12f, 0.86f, 0.5f}), ahead = unit(cross(right, {1.0f, 0.0f, 0.0f}) + Vec{0.3f, 0.0f, 0.0f});
                const Vec up = unit(cross(ahead, right));
                for (std::size_t at = from; at < to; ++at) {
                    const Picture p = draw_model(folder / fs::u8path(a.guns[at].model), {right, up}, 768, 512);
                    write_file(folder / fs::u8path(file(at)), png(p.rgba, static_cast<int>(p.width), static_cast<int>(p.height)));
                }
            });
            for (std::size_t at = from; at < to; ++at) a.menu_pictures[at] = file(at);
        });
    };
    picture("Disc Blade Gun pictures", 0, kLevels - 1);
    picture("Multi-Disc Gun picture", kLevels - 1, kLevels);

    // The icon and the vendor's text are not used yet: which ones they are is in the weapon table.

    // Which bank is whose comes from the models.
    part("Disc Blade Gun sounds", [&] {
        const auto file = [](const Recipe& r) { return kMade + r.name + ".wav"; };
        once(folder, "sounds", [&] {
            const std::size_t first = first_gun(data);
            const SoundBank guns[] = {gun_sounds(lumps, kGuns[first]), gun_sounds(lumps, kGuns[1 - first])};
            const Rac3Level rac3(level);
            const SoundBank common = rac3.sounds();
            for (const Recipe& r : kRecipes) {
                const SoundBank& bank = r.gun >= 0 ? guns[r.gun] : common;
                const std::size_t sound = r.gun >= 0 ? static_cast<std::size_t>(r.number) : rac3.sound_of(kDisc, r.number);
                write_file(folder / fs::u8path(file(r)), r.loops ? bank.loop(sound, r.volume, 0, 1) : bank.wav(sound, r.volume, 0, 1));
            }
        });
        for (const Recipe& r : kRecipes) a.noises[static_cast<std::size_t>(r.noise)].file = file(r);
    });
    return a;
}

}  // namespace rac3::disc_blade
