// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/plasma_whip/assets.hpp"

#include <algorithm>
#include <exception>
#include <stdexcept>
#include <utility>

#include "shared/gltf.hpp"
#include "shared/picture.hpp"
#include "shared/rac3_data.hpp"
#include "weapons/plasma_whip/pictures.hpp"

namespace rac3::plasma_whip {

namespace fs = std::filesystem;

namespace {
// In the mod's folder. The number goes up when what is made there changes.
const std::string kMade = "rac3/plasma_whip-1/";
// The handle, and the whip's links. Each with its class's own scale (+0x24) and the part of it RAC3 shows it at.
constexpr int kWhip = 6211, kLink = 6202, kTip = 6204, kWave = 7352;
constexpr float kHandleScale = 0.03911371901631355f * 0.3f, kLinkScale = 0.04077105f * 0.2f, kTipScale = 0.05678818f * 0.2f;
constexpr int kIcon = 60077, kName = 2722, kDescription = 2761;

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
constexpr Recipe kRecipes[] = {
    {Clip::Hum, "hum", "whip_hum", kWhip, 0, 1536, 35.0f, true},
    {Clip::StrongHum, "hum_v3", "whip_hum", kWhip, 3, 1740, 35.0f, true},
    {Clip::Swing, "swing", "whip_swing", kWhip, 1, 1843, 45.0f},
    {Clip::StrongSwing, "swing_v3", "whip_swing", kWhip, 4, 1740, 35.0f},
    {Clip::Hit, "hit", "whip_hit", kWhip, 6, 1740, 45.0f},
    {Clip::Empty, "empty", "empty", kTip, 0, 1740, 35.0f},
    {Clip::Wave, "wave", "whip_hum", kWave, 0, 1843, 35.0f, true},
};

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
    a.handle = {"assets/whip_handle.glb", "", "assets/whip_handle.glb", 1.0f};
    a.link = a.tip = {"assets/whip_link.glb", 1.0f};
    a.icon = "assets/plasma_whip_icon.png";
    a.menu_pictures.assign(kLevels, "assets/plasma_whip_picture.png");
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
    const auto model = [&](int moby_class) {
        return Model(read_file(copy_model(data, model_of(moby_class), folder / fs::u8path(kMade + "models"))));
    };

    // All or none: they are made for each other.
    part("Plasma Whip effects", [&] {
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

    part("Plasma Whip handle", [&] {
        // Beside the pictures OpenRAC exported with it.
        const auto file = [](const char* what) { return kMade + "models/level_01/mobys/plasma_whip" + what + ".glb"; };
        once(folder, "handle", [&] {
            Model whole = model(kWhip);
            whole.light(1.0f);
            write_file(folder / fs::u8path(file("")), whole.glb());
            // In the hand what glows is a model of its own, whose tint is its colour.
            Model body = model(kWhip), glow = body;
            body.light(Model::kBrightest), glow.light(Model::kBrightest);
            if (glow.keep(true) && body.keep(false)) {
                write_file(folder / fs::u8path(file("_body")), body.glb());
                write_file(folder / fs::u8path(file("_glow")), glow.glb());
            }
        });
        const bool glows = fs::exists(folder / fs::u8path(file("_glow")));
        a.handle = {glows ? file("_body") : file(""), glows ? file("_glow") : "", file(""), kHandleScale};
    });

    part("Plasma Whip links", [&] {
        const auto file = [](const char* what) { return kMade + "models/level_01/mobys/plasma_whip_" + what + ".glb"; };
        once(folder, "links", [&] {
            for (const auto& [moby_class, name] : {std::pair{kLink, "link"}, std::pair{kTip, "tip"}}) {
                Model m = model(moby_class);
                m.light(1.0f);
                write_file(folder / fs::u8path(file(name)), m.glb());
            }
        });
        a.link = {file("link"), kLinkScale}, a.tip = {file("tip"), kTipScale};
    });

    part("Plasma Whip picture", [&] {
        if (a.handle.whole == own_assets().handle.whole) throw std::runtime_error("there is no handle of RAC3's to draw");
        const std::string file = kMade + "picture.png";
        once(folder, "picture", [&] {
            // From its left and a little above and ahead, as the guns'. The whip leaves it at +x.
            const Vec right = unit({0.12f, 0.86f, 0.5f}), ahead = unit(cross(right, {1.0f, 0.0f, 0.0f}) + Vec{0.3f, 0.0f, 0.0f});
            const Picture p = draw_model(folder / fs::u8path(a.handle.whole), {right, unit(cross(ahead, right))}, 768, 512);
            write_file(folder / fs::u8path(file), png(p.rgba, static_cast<int>(p.width), static_cast<int>(p.height)));
        });
        a.menu_pictures.assign(kLevels, file);
    });

    part("Plasma Whip icon", [&] {
        const std::string file = kMade + "icon.png";
        once(folder, "icon", [&] { write_file(folder / fs::u8path(file), Rac3Level(level).icon(kIcon)); });
        a.icon = file;
    });

    part("Plasma Whip description", [&] {
        const fs::path file = folder / fs::u8path(kMade + "description.txt");
        once(folder, "description", [&] {
            const Rac3Level rac3(level);
            if (rac3.text(kName) != "Plasma Whip") throw std::runtime_error("this disc has its texts in another order");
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

    part("Plasma Whip sounds", [&] {
        const auto file = [](const Recipe& r) { return kMade + r.name + ".wav"; };
        once(folder, "sounds", [&] {
            const SoundBank gun = gun_sounds(lumps, kWhip);
            const Rac3Level rac3(level);
            const SoundBank common = rac3.sounds();
            for (const Recipe& r : kRecipes) {
                const bool held = r.moby_class == kWhip;
                const SoundBank& bank = held ? gun : common;
                const std::size_t sound = held ? static_cast<std::size_t>(r.number) : rac3.sound_of(r.moby_class, r.number);
                write_file(folder / fs::u8path(file(r)), r.loops ? bank.loop(sound, r.volume, 0, 1) : bank.wav(sound, r.volume, 0, 1));
            }
        });
        for (const Recipe& r : kRecipes) a.sounds[static_cast<std::size_t>(r.clip)].file = file(r);
    });
    return a;
}

}  // namespace rac3::plasma_whip
