// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/annihilator/assets.hpp"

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
#include "weapons/annihilator/balance.hpp"
#include "weapons/annihilator/pictures.hpp"

namespace rac3::annihilator {

namespace fs = std::filesystem;

namespace {
// In the mod's folder. The number goes up when what is made there changes.
const std::string kMade = "rac3/annihilator-1/";
// V1 to V4's and V5's, with their classes' own scales (+0x24).
constexpr int kGun = 6244, kLastGun = 6279;
constexpr float kGunScale = 0.0612540f, kLastGunScale = 0.0508839f;
constexpr float kLastRecoilSpeed = 2.0f;
constexpr float kSteadyGlow = GunGlow::kRest / 128.0f;
constexpr int kRocket = 6292, kMine = 6295, kSeeker = 2690;
constexpr float kRocketScale = 0.0138422f, kMineScale = 0.0552531f;  // their classes' own
constexpr int kIcon = 60081, kName = 2728, kDescription = 2767;

struct Recipe {
    Noise noise;
    const char* name;
    const char* own;  // this mod's, for players without RAC3
    int from;         // the class whose sound it is
    int number;       // of the sound
    int volume;       // of 1024
    float range;
    int pitch = 0;    // in 128ths of a semitone
};
// annihilator_update, annihilator_missile_update, bouncer_bomblet_update and small_missile_flight play these.
// Volumes, ranges and pitches are the classes' own.
constexpr Recipe kRecipes[] = {
    {Noise::Shot, "shot", "annihilator_shot", kGun, 0, 1740, 35.0f},
    {Noise::LastShot, "shot_v5", "decimator_shot", kLastGun, 0, 1740, 35.0f},
    {Noise::Empty, "empty", "empty", kGun, 1, 1433, 35.0f, 381},
    {Noise::LastEmpty, "empty_v5", "empty", kLastGun, 1, 1433, 35.0f},
    {Noise::Blast, "blast", "blast", kRocket, 0, 1740, 64.0f},
    {Noise::LastBlast, "blast_v5", "blast", kRocket, 1, 1740, 64.0f},
    {Noise::MineBounce, "mine_bounce", "mine_bounce", kMine, 0, 1433, 40.0f},
    {Noise::MineBurst, "mine_burst", "blast", kMine, 1, 1945, 48.0f},
    {Noise::SeekerBurst, "seeker_burst", "blast", kSeeker, 0, 1740, 64.0f},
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
    a.icon = "assets/annihilator_icon.png";
    a.menu_pictures.assign(kLevels, "assets/annihilator_picture.png");
    for (const Recipe& r : kRecipes) a.noises[static_cast<std::size_t>(r.noise)] = {std::string("assets/") + r.own + ".wav", r.range};
    // About as large as RAC3's.
    a.rocket = {"assets/missile.glb", 1.8f}, a.last_rocket = {"assets/missile.glb", 2.9f};
    a.mine = {"assets/mine.glb", 0.25f}, a.heavy_mine = {"assets/mine.glb", 0.5f};
    a.seeker = {"assets/missile.glb", 1.5f};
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
    part("Annihilator effects", [&] {
        const auto file = [&](int number) { return folder / fs::u8path(kMade + "effect_" + std::to_string(number) + ".bin"); };
        once(folder, "effects", [&] {
            const Rac3Level rac3(level);
            for (const int number : kArtNumbers) write_file(file(number), rac3.effect(number).file());
        });
        std::vector<EffectPicture> all;
        for (const int number : kArtNumbers) all.push_back(EffectPicture::from_file(read_file(file(number))));
        a.pictures = std::move(all);
    });

    const auto shape = [&](const char* name, int moby_class, const std::function<void(const std::string&)>& use) {
        part(name, [&] {
            const std::string file = kMade + "models/level_01/mobys/annihilator_shot_" + std::to_string(moby_class) + ".glb";
            once(folder, name + std::string(" lit"), [&] {
                // Whatever glows on it would be black as OpenRAC exports it: Model::light says why.
                Model body(read_file(copy_model(data, model_of(moby_class), folder / fs::u8path(kMade + "models"))));
                body.light(1.0f);
                write_file(folder / fs::u8path(file), body.glb());
            });
            use(file);
        });
    };
    // annihilator_missile_spawn, bouncer_bomblet_spawn and small_missile_spawn scale them so.
    shape("Annihilator rocket", kRocket, [&](const std::string& mesh) {
        a.rocket = {mesh, kRocketScale * 2.5f}, a.last_rocket = {mesh, kRocketScale * 4.0f};
    });
    shape("Annihilator mine", kMine, [&](const std::string& mesh) {
        a.mine = {mesh, kMineScale * 0.275f}, a.heavy_mine = {mesh, kMineScale * 0.55f};
    });
    shape("Decimator small rocket", kSeeker, [&](const std::string& mesh) { a.seeker = {mesh, 0.025f}; });

    // V2 to V4 add a part each (+0x7C, a bit for each: 1, 3 and 7). OpenRAC exports them as classes 100000 + 16
    // times the gun's.
    const auto gun = [&](const char* name, std::size_t from, std::size_t to, float scale, float recoil_speed, const std::vector<int>& classes) {
        part(name, [&] {
            const auto file = [&](std::size_t at, const char* what) {
                return kMade + "models/level_01/mobys/annihilator_v" + std::to_string(at + 1) + what + ".glb";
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
                a.guns[at] = {file(at, "_body"), file(at, "_glow"), file(at, ""), scale, clip_seconds(model, 0), clip_seconds(model, 2), recoil_speed};
            }
        });
    };
    gun("Annihilator gun", 0, kLevels - 1, kGunScale, 1.0f, {kGun, 199904, 199905, 199906});
    gun("Decimator gun", kLevels - 1, kLevels, kLastGunScale, kLastRecoilSpeed, {kLastGun});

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
    picture("Annihilator pictures", 0, kLevels - 1);
    picture("Decimator picture", kLevels - 1, kLevels);

    part("Annihilator icon", [&] {
        const std::string file = kMade + "icon.png";
        once(folder, "icon", [&] { write_file(folder / fs::u8path(file), Rac3Level(level).icon(kIcon)); });
        a.icon = file;
    });

    part("Annihilator description", [&] {
        const fs::path file = folder / fs::u8path(kMade + "description.txt");
        once(folder, "description", [&] {
            const Rac3Level rac3(level);
            if (rac3.text(kName) != "Annihilator") throw std::runtime_error("this disc has its texts in another order");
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

    part("Annihilator sounds", [&] {
        const auto file = [](const Recipe& r) { return kMade + r.name + ".wav"; };
        once(folder, "sounds", [&] {
            const SoundBank gun = gun_sounds(lumps, kGun), last = gun_sounds(lumps, kLastGun);
            const Rac3Level rac3(level);
            const SoundBank common = rac3.sounds();
            for (const Recipe& r : kRecipes) {
                const bool guns = r.from == kGun || r.from == kLastGun;
                const SoundBank& bank = r.from == kGun ? gun : r.from == kLastGun ? last : common;
                const std::size_t sound = guns ? static_cast<std::size_t>(r.number) : rac3.sound_of(r.from, r.number);
                write_file(folder / fs::u8path(file(r)), bank.wav(sound, r.volume, r.pitch, 1));
            }
        });
        for (const Recipe& r : kRecipes) a.noises[static_cast<std::size_t>(r.noise)].file = file(r);
    });
    return a;
}

}  // namespace rac3::annihilator
