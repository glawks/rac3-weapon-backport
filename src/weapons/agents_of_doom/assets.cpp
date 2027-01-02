// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/agents_of_doom/assets.hpp"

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
#include "weapons/agents_of_doom/balance.hpp"
#include "weapons/agents_of_doom/pictures.hpp"

namespace rac3::agents_of_doom {

namespace fs = std::filesystem;

namespace {
// In the mod's folder. The number goes up when what is made there changes.
const std::string kMade = "rac3/agents_of_doom-1/";
constexpr int kGlove = 6226, kPod = 6227, kAgent = 6874, kRocket = 2690;
// What V2 to V4 and V5 add to an agent, and what each has on its back: bits of its class's moving parts, which OpenRAC
// exports as classes 100000 + 16 times the agent's.
constexpr int kPack = 209984, kLaunchers = 209986, kGun = 209987;
constexpr float kAgentScale = 0.098261259496212f, kPodScale = 0.007885503582656384f * 1.2f, kRocketScale = 0.015f;
// The class's points the code asks for, by the joint each is on. RAC3 has the two eyes beside the head's own.
constexpr std::array<std::size_t, Parts::Count> kJoints = {52, 21, 6, 11, 17};
constexpr float kGlow = 120.0f / 128.0f;  // 0x787878: the agent class's own (+0x40)
constexpr int kIcon = 60080, kName = 198, kDescription = 2765;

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
        {Clip::Empty, "empty", "empty", kGlove, 0, 1024, 35.0f, {381}},
        {Clip::Spawn, "spawn", "agents_spawn", kAgent, 3, 1331, 50.0f, {-889, 0, 889}},
        {Clip::Step, "step", "agents_step", kAgent, 5, 409, 20.0f, {1270, 1588, 1905}},
        {Clip::OtherStep, "step_other", "agents_step", kAgent, 6, 409, 20.0f, {1270, 1588, 1905}},
        {Clip::Bullet, "bullet", "agents_bullet", kAgent, 7, 1638, 35.0f},
        {Clip::Rocket, "rocket", "agents_rocket", kAgent, 8, 1638, 45.0f},
        {Clip::Burst, "burst", "agents_burst", kAgent, 0, 2048, 50.0f, {-762, 0, 762}},
        {Clip::Jets, "jets", "agents_jets", kAgent, 9, 348, 15.0f, {0}, true},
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
    a.glove = {"assets/agents_glove.glb", 1.0f};
    a.pod = {"assets/agents_pod.glb", 1.0f};
    a.rocket = {"assets/agents_rocket.glb", 1.0f};
    a.agents = {{{"assets/agents_agent.glb", 1.0f}, {"assets/agents_agent_gun.glb", 1.0f}, {"assets/agents_agent_rockets.glb", 1.0f}}};
    a.icon = "assets/agents_icon.png";
    a.menu_pictures.assign(kLevels, "assets/agents_picture.png");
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
    part("Agents of Doom effects", [&] {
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

    const auto model = [&](int moby_class) { return Model(read_file(copy_model(data, model_of(moby_class), folder / fs::u8path(kMade + "models")))); };
    const auto made = [&](const std::string& name) { return kMade + "models/level_01/mobys/" + name + ".glb"; };

    part("Agents of Doom glove", [&] {
        once(folder, "glove", [&] {
            Model glove = model(kGlove);
            glove.light(1.0f);
            write_file(folder / fs::u8path(made("agents_glove")), glove.glb());
        });
        a.glove = {made("agents_glove"), kGloveScale};
    });

    // All or none: the agents' movements and the places of their parts go together.
    part("Agents of Doom", [&] {
        constexpr std::array<const char*, kBodies> kNames = {"agents_v1", "agents_v2", "agents_v5"};
        const fs::path places = folder / fs::u8path(kMade + "parts.bin");
        once(folder, "agents", [&] {
            const std::array<std::vector<int>, kBodies> adds = {{{kPack}, {kPack, kGun}, {kPack, kLaunchers}}};
            const Model bare = model(kAgent);
            for (std::size_t i = 0; i < kBodies; ++i) {
                Model whole = bare;
                for (const int c : adds[i]) whole.add(model(c));
                whole.light(kGlow);
                write_file(folder / fs::u8path(made(kNames[i])), whole.glb());
            }
            const Bytes glb = bare.glb();
            PartPlaces::Table table;
            for (std::size_t clip = 0; clip < kMoves; ++clip) {
                std::vector<float> seconds;
                const int steps = static_cast<int>(std::lround(clip_seconds(glb, clip) * 60.0f / kSampleTicks));
                for (int i = 0; i <= steps; ++i) seconds.push_back(static_cast<float>(i) * kSampleTicks / 60.0f);
                for (std::size_t p = 0; p < Parts::Count; ++p) {
                    for (const Vec& at : bare.track(clip, kJoints[p], seconds)) table[clip][p].push_back(at * kAgentScale);
                }
            }
            write_file(places, PartPlaces::file(table));
        });
        a.parts = PartPlaces::from_file(read_file(places));
        for (std::size_t i = 0; i < kBodies; ++i) a.agents[i] = {made(kNames[i]), kAgentScale};
        a.moves = true;
    });

    const auto shape = [&](const char* name, const char* file, int moby_class, float scale, Shape& out) {
        part(name, [&] {
            once(folder, file, [&] {
                Model whole = model(moby_class);
                whole.light(1.0f);
                write_file(folder / fs::u8path(made(file)), whole.glb());
            });
            out = {made(file), scale};
        });
    };
    shape("Agents of Doom pod", "agents_pod", kPod, kPodScale, a.pod);
    shape("Agents of Dread rocket", "agents_rocket", kRocket, kRocketScale, a.rocket);

    part("Agents of Doom picture", [&] {
        if (a.glove.mesh.rfind(kMade, 0) != 0) throw std::runtime_error("there is no glove of RAC3's to draw");
        const std::string file = kMade + "picture.png";
        once(folder, "picture", [&] {
            // From its left and a little above and ahead. The fingers are at -y and its top at +z.
            const Vec right = unit({0.45f, 0.9f, 0.0f}), up = unit({-0.45f, 0.22f, 0.9f});
            const Picture p = draw_model(folder / fs::u8path(a.glove.mesh), {right, unit(up - right * dot(up, right))}, 768, 512);
            write_file(folder / fs::u8path(file), png(p.rgba, static_cast<int>(p.width), static_cast<int>(p.height)));
        });
        a.menu_pictures.assign(kLevels, file);
    });

    part("Agents of Doom icon", [&] {
        const std::string file = kMade + "icon.png";
        once(folder, "icon", [&] { write_file(folder / fs::u8path(file), Rac3Level(level).icon(kIcon)); });
        a.icon = file;
    });

    part("Agents of Doom description", [&] {
        const fs::path file = folder / fs::u8path(kMade + "description.txt");
        once(folder, "description", [&] {
            const Rac3Level rac3(level);
            if (rac3.text(kName) != "Agents of Doom") throw std::runtime_error("this disc has its texts in another order");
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

    part("Agents of Doom sounds", [&] {
        const auto file = [](const Recipe& r, std::size_t pitch) { return kMade + r.name + (pitch == 0 ? "" : std::to_string(pitch + 1)) + ".wav"; };
        once(folder, "sounds", [&] {
            const SoundBank glove = gun_sounds(lumps, kGlove);
            const Rac3Level rac3(level);
            const SoundBank common = rac3.sounds();
            for (const Recipe& r : recipes()) {
                const bool held = r.moby_class == kGlove;
                const SoundBank& bank = held ? glove : common;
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

}  // namespace rac3::agents_of_doom
