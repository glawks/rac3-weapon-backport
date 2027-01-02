// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/infector/assets.hpp"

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
#include "weapons/infector/balance.hpp"
#include "weapons/infector/pictures.hpp"

namespace rac3::infector {

namespace fs = std::filesystem;

namespace {
// In the mod's folder. The number goes up when what is made there changes.
const std::string kMade = "rac3/infector-1/";
// V1 to V4's and V5's, with their classes' own scales (+0x24), and the blob all its shots are.
constexpr int kGun = 6241, kLastGun = 6278, kBlob = 7685, kBomb = 6282, kSmall = 6297;
constexpr float kGunScale = 0.04585149511694908f, kLastGunScale = 0.044699776917696f;
constexpr float kOwnBlob = 22.3f;  // the mod's own has a radius of 1, and RAC3's is this large
constexpr int kIcon = 60075, kName = 2721, kDescription = 2762;

struct Recipe {
    Clip clip;
    const char* name;
    const char* own;  // this mod's, for players without RAC3
    int moby_class;
    int number;       // of the class's sound
    int volume;       // of 1024
    float range;
    std::vector<int> pitches = {0};  // in 128ths of a semitone
};
// Volumes, ranges and pitches are the classes' own. RAC3 picks the bursts' pitches at random from a range: some from it.
const std::vector<Recipe>& recipes() {
    static const std::vector<Recipe> all = {
        {Clip::Shot, "shot", "infector_shot", kGun, 0, 1536, 35.0f},
        {Clip::LastShot, "shot_v5", "infecto_bomb_shot", kLastGun, 0, 1740, 45.0f},
        {Clip::Empty, "empty", "empty", kGun, 2, 1228, 35.0f, {381}},
        {Clip::LastEmpty, "empty_v5", "empty", kLastGun, 1, 1228, 35.0f, {381}},
        {Clip::Bounce, "bounce", "infector_bounce", kBlob, 0, 1228, 60.0f},
        {Clip::Burst, "burst", "infector_burst", kBlob, 1, 1433, 60.0f},
        {Clip::BombBurst, "burst_v5", "infecto_bomb_burst", kBomb, 0, 1433, 40.0f, {-508, -254, 0}},
        {Clip::SmallBurst, "burst_small", "infector_burst", kSmall, 0, 1228, 32.0f, {-508, -127, 254}},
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
}  // namespace

Assets own_assets() {
    Assets a;
    a.pictures = own_pictures();
    a.guns.resize(kLevels);
    a.blob = {"assets/infector_blob.glb", kOwnBlob};
    a.icon = "assets/infector_icon.png";
    a.menu_pictures.assign(kLevels, "assets/infector_picture.png");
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
    part("Infector effects", [&] {
        const auto file = [&](std::size_t art) {
            return folder / fs::u8path(kMade + (art < kFirstParticle ? "effect_" : "particle_") + std::to_string(kArtNumbers[art]) + ".bin");
        };
        once(folder, "effects", [&] {
            const Rac3Level rac3(level);
            for (std::size_t i = 0; i < kFirstOwn; ++i) {
                write_file(file(i), (i < kFirstParticle ? rac3.effect(kArtNumbers[i]) : rac3.particle(kArtNumbers[i])).file());
            }
        });
        std::vector<EffectPicture> all = own_pictures();
        for (std::size_t i = 0; i < kFirstOwn; ++i) all[i] = EffectPicture::from_file(read_file(file(i)));
        a.pictures = std::move(all);
    });

    // V2, V3 and V4 add a part each (infector_update's bangles, a bit for each). OpenRAC exports them as classes
    // 100000 + 16 times the gun's.
    const auto gun = [&](const char* name, std::size_t from, std::size_t to, float scale, const std::vector<int>& classes) {
        part(name, [&] {
            const auto file = [&](std::size_t at, const char* what) {
                return kMade + "models/level_01/mobys/infector_v" + std::to_string(at + 1) + what + ".glb";
            };
            once(folder, name, [&] {
                std::vector<Model> pieces;
                for (const int c : classes) {
                    pieces.emplace_back(read_file(copy_model(data, model_of(c), folder / fs::u8path(kMade + "models"))));
                }
                Model whole = pieces.front();
                for (std::size_t at = from; at < to; ++at) {
                    if (at > from && at - from < pieces.size()) whole.add(pieces[at - from]);
                    Model steady = whole;
                    steady.light(GunGlow::kRest / 128.0f);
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
                a.guns[at] = {file(at, "_body"), file(at, "_glow"), file(at, ""), scale, clip_seconds(model, 0), clip_seconds(model, 1), clip_seconds(model, 2)};
            }
        });
    };
    gun("Infector gun", 0, kLevels - 1, kGunScale, {kGun, 199856, 199857, 199858});
    gun("Infecto-Bomb gun", kLevels - 1, kLevels, kLastGunScale, {kLastGun});

    part("Infector blob", [&] {
        once(folder, "blob", [&] {
            Model model(read_file(copy_model(data, model_of(kBlob), folder / fs::u8path(kMade + "models"))));
            model.light(Model::kBrightest);
            write_file(folder / fs::u8path(kMade + "blob.glb"), model.glb());
        });
        a.blob = {kMade + "blob.glb", 1.0f};
    });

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
    picture("Infector pictures", 0, kLevels - 1);
    picture("Infecto-Bomb picture", kLevels - 1, kLevels);

    part("Infector icon", [&] {
        const std::string file = kMade + "icon.png";
        once(folder, "icon", [&] { write_file(folder / fs::u8path(file), Rac3Level(level).icon(kIcon)); });
        a.icon = file;
    });

    part("Infector description", [&] {
        const fs::path file = folder / fs::u8path(kMade + "description.txt");
        once(folder, "description", [&] {
            const Rac3Level rac3(level);
            if (rac3.text(kName) != "Infector") throw std::runtime_error("this disc has its texts in another order");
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

    part("Infector sounds", [&] {
        const auto file = [](const Recipe& r, std::size_t pitch) { return kMade + r.name + (pitch == 0 ? "" : std::to_string(pitch + 1)) + ".wav"; };
        once(folder, "sounds", [&] {
            const SoundBank gun = gun_sounds(lumps, kGun), last = gun_sounds(lumps, kLastGun);
            const Rac3Level rac3(level);
            const SoundBank common = rac3.sounds();
            for (const Recipe& r : recipes()) {
                const bool held = r.moby_class == kGun || r.moby_class == kLastGun;
                const SoundBank& bank = !held ? common : r.moby_class == kGun ? gun : last;
                const std::size_t sound = held ? static_cast<std::size_t>(r.number) : rac3.sound_of(r.moby_class, r.number);
                for (std::size_t i = 0; i < r.pitches.size(); ++i) write_file(folder / fs::u8path(file(r, i)), bank.wav(sound, r.volume, r.pitches[i], 1));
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

}  // namespace rac3::infector
