// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/spitting_hydra/assets.hpp"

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
#include "weapons/spitting_hydra/balance.hpp"
#include "weapons/spitting_hydra/pictures.hpp"

namespace rac3::spitting_hydra {

namespace fs = std::filesystem;

namespace {
// In the mod's folder. The number goes up when what is made there changes.
const std::string kMade = "rac3/spitting-hydra-2/";
// V1 to V4's and V5's, with their classes' own scales (+0x24).
constexpr int kGun = 6222, kLastGun = 6991;
constexpr float kGunScale = 0.0404901691f, kLastGunScale = 0.0575591400f;
constexpr float kSteadyGlow = GunGlow::kRest / 128.0f;
constexpr int kIcon = 60090, kName = 196, kDescription = 2764;

struct Recipe {
    Noise noise;
    bool last;        // V5's gun
    const char* name;
    const char* own;  // this mod's, for players without RAC3
    int number;       // of the gun's sound
    int volume;       // of 1024
    float range;
    int pitch = 0;    // in 128ths of a semitone
    bool loops = false;
};
// hydra_update plays these. Volumes, ranges and pitches are the classes' own.
constexpr Recipe kRecipes[] = {
    {Noise::Take, false, "take", "hydra_take", 0, 1024, 64.0f},
    {Noise::Take, true, "take_v5", "hydra_take", 0, 1126, 64.0f, -254},
    {Noise::Shot, false, "shot", "hydra_shot", 1, 1433, 35.0f},
    {Noise::Shot, true, "shot_v5", "hydra_shot", 1, 1638, 35.0f},
    {Noise::Charge, false, "charge", "hydra_charge", 2, 1638, 35.0f, 0, true},
    {Noise::Charge, true, "charge_v5", "hydra_charge", 2, 1638, 35.0f, 0, true},
    {Noise::Empty, false, "empty", "empty", 3, 1228, 35.0f, 381},
    {Noise::Empty, true, "empty_v5", "empty", 3, 1638, 35.0f, 381},
    {Noise::Fizzle, false, "fizzle", "hydra_fizzle", 5, 1024, 35.0f},
    {Noise::Fizzle, true, "fizzle_v5", "hydra_fizzle", 5, 1024, 35.0f},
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
}  // namespace

Assets own_assets() {
    Assets a;
    a.pictures = own_pictures();
    a.guns.resize(kLevels);
    a.icon = "assets/spitting_hydra_icon.png";
    a.menu_pictures.assign(kLevels, "assets/spitting_hydra_picture.png");
    for (const Recipe& r : kRecipes) a.noises[clip_of(r.noise, r.last)] = {std::string("assets/") + r.own + ".wav", r.range};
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
    part("Spitting Hydra effects", [&] {
        const auto file = [&](std::size_t art) {
            return folder / fs::u8path(kMade + (art < kFirstParticle ? "effect_" : "particle_") + std::to_string(kArtNumbers[art]) + ".bin");
        };
        once(folder, "effects", [&] {
            const Rac3Level rac3(level);
            for (std::size_t i = 0; i < kArts; ++i) {
                write_file(file(i), (i < kFirstParticle ? rac3.effect(kArtNumbers[i]) : rac3.particle(kArtNumbers[i])).file());
            }
        });
        std::vector<EffectPicture> all;
        for (std::size_t i = 0; i < kArts; ++i) all.push_back(EffectPicture::from_file(read_file(file(i))));
        a.pictures = std::move(all);
    });

    // V2 to V4 add a part each (hydra_update's bangles, +0x7C). OpenRAC exports them as classes 100000 + 16
    // times the gun's.
    const auto gun = [&](const char* name, std::size_t from, std::size_t to, float scale, const std::vector<int>& classes) {
        part(name, [&] {
            const auto file = [&](std::size_t at, const char* what) {
                return kMade + "models/level_01/mobys/hydra_v" + std::to_string(at + 1) + what + ".glb";
            };
            once(folder, name, [&] {
                std::vector<Model> pieces;
                for (const int c : classes) {
                    pieces.emplace_back(read_file(copy_model(data, model_of(c), folder / fs::u8path(kMade + "models"))));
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
                a.guns[at] = {file(at, "_body"), file(at, "_glow"), file(at, ""), scale, clip_seconds(model, 0), clip_seconds(model, 1), clip_seconds(model, 2)};
            }
        });
    };
    gun("Spitting Hydra gun", 0, kLevels - 1, kGunScale, {kGun, 199552, 199553, 199554});
    gun("Tempest gun", kLevels - 1, kLevels, kLastGunScale, {kLastGun});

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
    picture("Spitting Hydra pictures", 0, kLevels - 1);
    picture("Tempest picture", kLevels - 1, kLevels);

    part("Spitting Hydra icon", [&] {
        const std::string file = kMade + "icon.png";
        once(folder, "icon", [&] { write_file(folder / fs::u8path(file), Rac3Level(level).icon(kIcon)); });
        a.icon = file;
    });

    part("Spitting Hydra description", [&] {
        const fs::path file = folder / fs::u8path(kMade + "description.txt");
        once(folder, "description", [&] {
            const Rac3Level rac3(level);
            if (rac3.text(kName) != "Spitting Hydra") throw std::runtime_error("this disc has its texts in another order");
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

    part("Spitting Hydra sounds", [&] {
        const auto file = [](const Recipe& r) { return kMade + r.name + ".wav"; };
        once(folder, "sounds", [&] {
            const SoundBank gun = gun_sounds(lumps, kGun), last = gun_sounds(lumps, kLastGun);
            for (const Recipe& r : kRecipes) {
                const SoundBank& bank = r.last ? last : gun;
                const auto sound = static_cast<std::size_t>(r.number);
                write_file(folder / fs::u8path(file(r)), r.loops ? bank.loop(sound, r.volume, r.pitch, 1) : bank.wav(sound, r.volume, r.pitch, 1));
            }
        });
        for (const Recipe& r : kRecipes) a.noises[clip_of(r.noise, r.last)].file = file(r);
    });
    return a;
}

}  // namespace rac3::spitting_hydra
