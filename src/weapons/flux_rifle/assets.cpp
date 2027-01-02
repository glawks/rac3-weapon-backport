// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/flux_rifle/assets.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <stdexcept>
#include <utility>

#include "shared/gltf.hpp"
#include "shared/picture.hpp"
#include "shared/rac3_data.hpp"
#include "weapons/flux_rifle/balance.hpp"
#include "weapons/flux_rifle/pictures.hpp"

namespace rac3::flux_rifle {

namespace fs = std::filesystem;

namespace {
// In the mod's folder. The number goes up when what is made there changes.
const std::string kMade = "rac3/flux-rifle-1/";
// With its class' own scale (+0x24).
constexpr int kGun = 3076;
constexpr float kGunScale = 0.051930591464042664f;
constexpr float kGlow = 140.0f / 128.0f;  // steady: hero_hand_item_glow does nothing for it
// What V2, V3 and V4 add (the gun's bangles, +0x7C, a bit for each). V5 looks like V4. OpenRAC exports them as classes
// 100000 + 16 times the gun's.
constexpr std::array<int, 3> kParts = {149216, 149217, 149218};
constexpr int kIcon = 60086, kName = 2723, kDescription = 2766;

struct Recipe {
    Noise noise;
    const char* name;
    const char* own;  // this mod's, for players without RAC3
    int volume;       // of 1024
    float range;
    std::vector<int> pitches = {0};  // in 128ths of a semitone, one of them each time
    bool loops = false;
};
// flux_scope_update plays these, each the gun's sound of its Noise's number. Volumes, ranges and pitches are the
// class' own. RAC3 plays a shot at any pitch up to two semitones off: five of them here.
const std::array<Recipe, kNoises>& recipes() {
    static const std::array<Recipe, kNoises> all = {{
        {Noise::Shot, "shot", "flux_shot", 1228, 64.0f, {-254, -127, 0, 127, 254}},
        {Noise::Empty, "empty", "empty", 1024, 30.0f, {381}},
        {Noise::ZoomIn, "zoom_in", "flux_zoom_in", 1740, 25.0f, {0}, true},
        {Noise::ZoomOut, "zoom_out", "flux_zoom_out", 1740, 25.0f, {0}, true},
    }};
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
    a.lenses = own_lenses();
    a.guns.resize(kLevels);
    a.icon = "assets/flux_rifle_icon.png";
    a.menu_pictures.assign(kLevels, "assets/flux_rifle_picture.png");
    for (const Recipe& r : recipes()) a.noises[static_cast<std::size_t>(r.noise)] = {{std::string("assets/") + r.own + ".wav"}, r.range};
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
    part("Flux Rifle effects", [&] {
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

    part("Flux Rifle scope", [&] {
        const auto file = [&](std::size_t lens) { return folder / fs::u8path(kMade + "effect_" + std::to_string(kLensNumbers[lens]) + ".bin"); };
        once(folder, "scope", [&] {
            const Rac3Level rac3(level);
            for (std::size_t i = 0; i < kLenses; ++i) write_file(file(i), rac3.effect(kLensNumbers[i]).file());
        });
        std::vector<EffectPicture> all;
        for (std::size_t i = 0; i < kLenses; ++i) all.push_back(EffectPicture::from_file(read_file(file(i))));
        a.lenses = std::move(all);
    });

    part("Flux Rifle gun", [&] {
        const auto file = [&](std::size_t at) { return kMade + "models/level_01/mobys/flux_rifle_v" + std::to_string(std::min(at, kParts.size()) + 1) + ".glb"; };
        once(folder, "gun", [&] {
            const auto piece = [&](int moby_class) { return Model(read_file(copy_model(data, model_of(moby_class), folder / fs::u8path(kMade + "models")))); };
            Model whole = piece(kGun);
            for (std::size_t at = 0; at <= kParts.size(); ++at) {
                if (at > 0) whole.add(piece(kParts[at - 1]));
                Model lit = whole;
                lit.light(kGlow);
                write_file(folder / fs::u8path(file(at)), lit.glb());
            }
        });
        std::vector<Gun> guns;
        for (std::size_t at = 0; at < kLevels; ++at) {
            const Bytes model = read_file(folder / fs::u8path(file(at)));
            guns.push_back({file(at), kGunScale, clip_seconds(model, 0), clip_seconds(model, 1), clip_seconds(model, 2)});
        }
        a.guns = std::move(guns);
    });

    part("Flux Rifle pictures", [&] {
        if (a.guns.front().model.empty()) throw std::runtime_error("there is no gun of RAC3's to draw");
        const auto file = [](std::size_t at) { return kMade + "picture_v" + std::to_string(at + 1) + ".png"; };
        once(folder, "pictures", [&] {
            // From its left and a little above and ahead. The barrel is at -y and its top at +x.
            const Vec right = unit({0.12f, 0.86f, 0.5f}), ahead = unit(cross(right, {1.0f, 0.0f, 0.0f}) + Vec{0.3f, 0.0f, 0.0f});
            const Vec up = unit(cross(ahead, right));
            for (std::size_t at = 0; at < kLevels; ++at) {
                const Picture p = draw_model(folder / fs::u8path(a.guns[at].model), {right, up}, 768, 512);
                write_file(folder / fs::u8path(file(at)), png(p.rgba, static_cast<int>(p.width), static_cast<int>(p.height)));
            }
        });
        for (std::size_t at = 0; at < kLevels; ++at) a.menu_pictures[at] = file(at);
    });

    part("Flux Rifle icon", [&] {
        const std::string file = kMade + "icon.png";
        once(folder, "icon", [&] { write_file(folder / fs::u8path(file), Rac3Level(level).icon(kIcon)); });
        a.icon = file;
    });

    part("Flux Rifle description", [&] {
        const fs::path file = folder / fs::u8path(kMade + "description.txt");
        once(folder, "description", [&] {
            const Rac3Level rac3(level);
            if (rac3.text(kName) != "Flux Rifle") throw std::runtime_error("this disc has its texts in another order");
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

    part("Flux Rifle sounds", [&] {
        const auto file = [](const Recipe& r, std::size_t n) { return kMade + r.name + "_" + std::to_string(n + 1) + ".wav"; };
        once(folder, "sounds", [&] {
            const SoundBank bank = gun_sounds(lumps, kGun);
            for (const Recipe& r : recipes()) {
                const auto sound = static_cast<std::size_t>(r.noise);
                for (std::size_t n = 0; n < r.pitches.size(); ++n) {
                    write_file(folder / fs::u8path(file(r, n)),
                               r.loops ? bank.loop(sound, r.volume, r.pitches[n], 1) : bank.wav(sound, r.volume, r.pitches[n], 1));
                }
            }
        });
        for (const Recipe& r : recipes()) {
            std::vector<std::string>& files = a.noises[static_cast<std::size_t>(r.noise)].files;
            files.clear();
            for (std::size_t n = 0; n < r.pitches.size(); ++n) files.push_back(file(r, n));
        }
    });
    return a;
}

}  // namespace rac3::flux_rifle
