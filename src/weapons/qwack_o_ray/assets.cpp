// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/qwack_o_ray/assets.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <stdexcept>
#include <utility>

#include "shared/gltf.hpp"
#include "shared/picture.hpp"
#include "shared/rac3_data.hpp"
#include "weapons/qwack_o_ray/balance.hpp"
#include "weapons/qwack_o_ray/pictures.hpp"

namespace rac3::qwack_o_ray {

namespace fs = std::filesystem;

namespace {
// In the mod's folder. The number goes up when what is made there changes.
const std::string kMade = "rac3/qwack_o_ray-1/";
// V1 to V4's and V5's, with their classes' own scales (+0x24).
constexpr int kGun = 6256, kLastGun = 7267;
constexpr float kGunScale = 0.034723442047834396f, kLastGunScale = 0.04055264592170715f;
// The ducks, times what their own updates make of it, and what V3's has on besides.
constexpr int kDuck = 7107, kRunner = 6299, kBlitzer = 7486, kVest = 213712, kEgg = 7257, kFeather = 428;
constexpr float kDuckScale = 0.07977212965488434f * 0.9f, kRunnerScale = 0.07986485958099365f, kBlitzerScale = 0.11763773113489151f * 0.7f;
constexpr float kEggScale = 0.048761285841464996f * 0.25f, kFeatherScale = 0.00104167f * 9.0f;
constexpr float kRunnerGlow = 140.0f / 128.0f;  // 0x8C8C8C: its class's own (+0x40)
// The Blitzer's points, by the joint each is on.
constexpr std::array<std::size_t, kPoints> kJoints = {3, 7, 21, 22, 24, 26, 28, 30, 31, 33, 35, 37, 38, 14, 12, 13, 8, 9};
constexpr int kIcon = 60087, kName = 191, kDescription = 2771;

struct Recipe {
    Clip clip;
    const char* name;
    const char* own;  // this mod's, for players without RAC3
    int moby_class;
    int number;       // of the class's sound
    int volume;       // of 1024
    float range;
    bool loops = false;
};
// Volumes and ranges are the classes' own.
constexpr std::array<Recipe, kClips> kRecipes = {{
    {Clip::Ray, "ray", "qwack_ray", kGun, 0, 1433, 35.0f, true},
    {Clip::LastRay, "ray_v5", "qwack_ray", kLastGun, 0, 1740, 35.0f, true},
    {Clip::Turn, "turn", "qwack_turn", kGun, 1, 1024, 64.0f},
    {Clip::LastTurn, "turn_v5", "qwack_turn", kLastGun, 1, 1024, 64.0f},
    {Clip::Quack, "quack", "qwack_quack", kDuck, 0, 1024, 20.0f},
    {Clip::RunnerQuack, "quack_v4", "qwack_quack", kRunner, 0, 1024, 20.0f},
    {Clip::Ends, "ends", "qwack_ends", kDuck, 1, 1024, 20.0f},
    {Clip::RunnerEnds, "ends_v4", "qwack_ends", kRunner, 1, 1024, 20.0f},
    {Clip::Peck, "peck", "qwack_peck", kBlitzer, 3, 1536, 65.0f},
    {Clip::Bounce, "bounce", "qwack_bounce", kEgg, 0, 819, 45.0f},
    {Clip::Burst, "burst", "qwack_burst", kEgg, 1, 1433, 50.0f},
}};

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
    a.ducks = {{{"assets/qwack_duck.glb", 1.0f}, {"assets/qwack_duck.glb", 1.0f}, {"assets/qwack_duck_v4.glb", 1.0f}, {"assets/qwack_duck_v5.glb", 1.0f}}};
    a.egg = {"assets/qwack_egg.glb", 1.0f};
    a.feather = {"assets/qwack_feather.glb", 1.0f};
    a.icon = "assets/qwack_icon.png";
    a.menu_pictures.assign(kLevels, "assets/qwack_picture.png");
    for (const Recipe& r : kRecipes) a.sounds[static_cast<std::size_t>(r.clip)] = {std::string("assets/") + r.own + ".wav", r.range};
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
    part("Qwack-O-Ray effects", [&] {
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

    // V2, V3 and V4 add a part each (qwack_update's bangles). OpenRAC exports them as classes
    // 100000 + 16 times the gun's.
    const auto gun = [&](const char* name, std::size_t from, std::size_t to, float scale, const std::vector<int>& classes) {
        part(name, [&] {
            const auto file = [&](std::size_t at, const char* what) {
                return kMade + "models/level_01/mobys/qwack_o_ray_v" + std::to_string(at + 1) + what + ".glb";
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
                    // Either may have none.
                    const bool glows = glow.keep(true);
                    if (glows && !body.keep(false)) throw std::runtime_error("RAC3's gun is nothing but glow");
                    write_file(folder / fs::u8path(file(at, "_body")), body.glb());
                    if (glows) write_file(folder / fs::u8path(file(at, "_glow")), glow.glb());
                }
            });
            for (std::size_t at = from; at < to; ++at) {
                const Bytes model = read_file(folder / fs::u8path(file(at, "_body")));
                const bool glows = fs::exists(folder / fs::u8path(file(at, "_glow")));
                a.guns[at] = {file(at, "_body"), glows ? file(at, "_glow") : "", file(at, ""), scale, clip_seconds(model, 0), clip_seconds(model, 1), clip_seconds(model, 2)};
            }
        });
    };
    gun("Qwack-O-Ray gun", 0, kLevels - 1, kGunScale, {kGun, 200096, 200097, 200098});
    gun("Qwack-O-Blitzer gun", kLevels - 1, kLevels, kLastGunScale, {kLastGun});

    const auto model = [&](int moby_class) { return Model(read_file(copy_model(data, model_of(moby_class), folder / fs::u8path(kMade + "models")))); };
    const auto made = [&](const std::string& name) { return kMade + "models/level_01/mobys/" + name + ".glb"; };
    const auto shape = [&](const char* name, const char* file, const std::vector<int>& classes, float light, const Shape& like, Shape& out) {
        part(name, [&] {
            once(folder, file, [&] {
                Model whole = model(classes.front());
                for (std::size_t i = 1; i < classes.size(); ++i) whole.add(model(classes[i]));
                whole.light(light);
                write_file(folder / fs::u8path(made(file)), whole.glb());
            });
            out = {made(file), like.scale, like.moves};
        });
    };
    shape("Qwack-O-Ray ducks", "qwack_duck", {kDuck}, 1.0f, {"", kDuckScale, true}, a.ducks[0]);
    shape("Qwack-O-Ray V3 duck", "qwack_duck_v3", {kDuck, kVest}, 1.0f, {"", kDuckScale, true}, a.ducks[1]);
    shape("Qwack-O-Ray V4 duck", "qwack_duck_v4", {kRunner}, kRunnerGlow, {"", kRunnerScale, true}, a.ducks[2]);
    shape("Qwack-O-Ray egg", "qwack_egg", {kEgg}, 1.0f, {"", kEggScale}, a.egg);
    shape("Qwack-O-Ray feather", "qwack_feather", {kFeather}, 1.0f, {"", kFeatherScale}, a.feather);

    // All or none: its movements and the places of its points go together.
    part("Qwack-O-Blitzer duck", [&] {
        const fs::path places = folder / fs::u8path(kMade + "points.bin");
        once(folder, "qwack_duck_v5", [&] {
            Model whole = model(kBlitzer);
            const Bytes glb = whole.glb();
            Points::Table table;
            for (std::size_t clip = 0; clip < kMoves; ++clip) {
                std::vector<float> seconds;
                const int steps = static_cast<int>(std::lround(clip_seconds(glb, clip) * 60.0f / kSampleTicks));
                for (int i = 0; i <= steps; ++i) seconds.push_back(static_cast<float>(i) * kSampleTicks / 60.0f);
                for (std::size_t p = 0; p < kPoints; ++p) {
                    for (const Vec& at : whole.track(clip, kJoints[p], seconds)) table[clip][p].push_back(at * kBlitzerScale);
                }
            }
            write_file(places, Points::file(table));
            whole.light(1.0f);
            write_file(folder / fs::u8path(made("qwack_duck_v5")), whole.glb());
        });
        a.points = Points::from_file(read_file(places));
        a.ducks[3] = {made("qwack_duck_v5"), kBlitzerScale, true};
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
    picture("Qwack-O-Ray pictures", 0, kLevels - 1);
    picture("Qwack-O-Blitzer picture", kLevels - 1, kLevels);

    part("Qwack-O-Ray icon", [&] {
        const std::string file = kMade + "icon.png";
        once(folder, "icon", [&] { write_file(folder / fs::u8path(file), Rac3Level(level).icon(kIcon)); });
        a.icon = file;
    });

    part("Qwack-O-Ray description", [&] {
        const fs::path file = folder / fs::u8path(kMade + "description.txt");
        once(folder, "description", [&] {
            const Rac3Level rac3(level);
            if (rac3.text(kName) != "Qwack-O-Ray") throw std::runtime_error("this disc has its texts in another order");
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

    part("Qwack-O-Ray sounds", [&] {
        const auto file = [](const Recipe& r) { return kMade + r.name + ".wav"; };
        once(folder, "sounds", [&] {
            const SoundBank gun = gun_sounds(lumps, kGun), last = gun_sounds(lumps, kLastGun);
            const Rac3Level rac3(level);
            const SoundBank common = rac3.sounds();
            for (const Recipe& r : kRecipes) {
                const bool held = r.moby_class == kGun || r.moby_class == kLastGun;
                const SoundBank& bank = !held ? common : r.moby_class == kGun ? gun : last;
                const std::size_t sound = held ? static_cast<std::size_t>(r.number) : rac3.sound_of(r.moby_class, r.number);
                write_file(folder / fs::u8path(file(r)), r.loops ? bank.loop(sound, r.volume, 0, 1) : bank.wav(sound, r.volume, 0, 1));
            }
        });
        for (const Recipe& r : kRecipes) a.sounds[static_cast<std::size_t>(r.clip)].file = file(r);
    });
    return a;
}

}  // namespace rac3::qwack_o_ray
