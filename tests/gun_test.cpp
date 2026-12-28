// SPDX-License-Identifier: GPL-3.0-or-later
// The RY3NO's gun: putting its models together, its movements, and the light at its muzzle.
#include "check.hpp"

#include <cstring>
#include <filesystem>
#include <stdexcept>

#include "shared/gltf.hpp"
#include "shared/rumble.hpp"
#include "weapons/ry3no/assets.hpp"
#include "weapons/ry3no/ry3no.hpp"

using namespace rac3;
namespace fs = std::filesystem;

namespace {
template <class F>
bool throws(F f) {
    try {
        f();
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}
bool near(float a, float b) { return a - b < 1e-4f && b - a < 1e-4f; }

template <class T>
void put(Bytes& b, T v) {
    b.resize(b.size() + sizeof v);
    std::memcpy(b.data() + b.size() - sizeof v, &v, sizeof v);
}

// A made-up model as OpenRAC exports one: six corners in two triangles, the second of them glowing.
Bytes model(const std::string& picture, bool glows, int joints = 1) {
    Bytes data;
    for (int i = 0; i < 6; ++i) put(data, glows && i >= 3 ? -2.0f : -1.0f);
    for (std::uint32_t i = 0; i < 6; ++i) put(data, i);
    std::string bones = "0";
    for (int i = 1; i < joints; ++i) bones += "," + std::to_string(i);
    std::string json = R"({"asset":{"version":"2.0"},"bufferViews":[{"buffer":0,"byteLength":24},{"buffer":0,"byteOffset":24,"byteLength":24}],)"
                       R"("accessors":[{"bufferView":0,"componentType":5126,"count":6,"type":"SCALAR"},{"bufferView":1,"componentType":5125,"count":6,"type":"SCALAR"}],)"
                       R"("images":[{"uri":")" + picture + R"("}],"samplers":[{"wrapS":10497}],"textures":[{"source":0,"sampler":0}],)"
                       R"("materials":[{"name":"skin","pbrMetallicRoughness":{"baseColorTexture":{"index":0}}}],"nodes":[{"name":"joint_000"}],"skins":[{"joints":[)" + bones +
                       R"(]}],"meshes":[{"primitives":[{"attributes":{"_LIGHT_SLOT":0},"indices":1,"material":0}]}],"buffers":[{"byteLength":48}]})";
    json.resize((json.size() + 3) / 4 * 4, ' ');
    Bytes glb;
    put(glb, 0x46546C67u), put(glb, 2u), put(glb, static_cast<std::uint32_t>(28 + json.size() + data.size()));
    put(glb, static_cast<std::uint32_t>(json.size())), put(glb, 0x4E4F534Au);
    glb.insert(glb.end(), json.begin(), json.end());
    put(glb, static_cast<std::uint32_t>(data.size())), put(glb, 0x004E4942u);
    glb.insert(glb.end(), data.begin(), data.end());
    return glb;
}

struct Read {
    explicit Read(const Bytes& glb) {
        std::uint32_t length = 0;
        std::memcpy(&length, glb.data() + 12, 4);
        doc = Json::parse(std::string(glb.begin() + 20, glb.begin() + 20 + length));
        data.assign(glb.begin() + 28 + length, glb.end());
        std::uint32_t whole = 0;
        std::memcpy(&whole, glb.data() + 8, 4);
        CHECK(whole == glb.size() && doc.at("buffers").at(std::size_t{0}).at("byteLength").whole() == data.size());
    }
    const Json& primitive(std::size_t i) const { return doc.at("meshes").at(std::size_t{0}).at("primitives").at(i); }
    std::size_t primitives() const { return doc.at("meshes").at(std::size_t{0}).at("primitives").size(); }
    template <class T>
    T value(std::size_t accessor, std::size_t index) const {
        const Json& a = doc.at("accessors").at(accessor);
        const Json& v = doc.at("bufferViews").at(a.at("bufferView").whole());
        T out;
        std::memcpy(&out, data.data() + (v.find("byteOffset") ? v.at("byteOffset").whole() : 0) + index * sizeof out, sizeof out);
        return out;
    }
    Json doc;
    Bytes data;
};

void test_json() {
    const std::string text = R"({"a":[1,-2.50,true,null,"x\"]}"],"b":{},"c":[]})";
    CHECK(Json::parse(text).text() == text);
    CHECK(Json::parse(" [ 1 , 2 ] ").text() == "[1,2]");
    for (const char* bad : {"", "{", "[1,]x", "{\"a\"}", "[1 2]", "\"abc", "{} {}"}) CHECK(throws([&] { Json::parse(bad); }));
    CHECK(throws([] { Json::parse(std::string(100, '[')); }));
}

void test_models() {
    Model gun(model("a.png", true));
    gun.light(0.5f);
    const Read lit(gun.glb());
    CHECK(lit.primitives() == 2);
    // The first triangle as it was, the second bright in a material that brings it down to half.
    CHECK(lit.value<std::uint32_t>(lit.primitive(0).at("indices").whole(), 0) == 0);
    CHECK(lit.primitive(0).at("attributes").find("COLOR_0") == nullptr);
    CHECK(lit.value<std::uint32_t>(lit.primitive(1).at("indices").whole(), 0) == 3);
    CHECK(lit.value<float>(lit.primitive(1).at("attributes").at("COLOR_0").whole(), 17) == 8.0f);
    const Json& material = lit.doc.at("materials").at(lit.primitive(1).at("material").whole()).at("pbrMetallicRoughness");
    CHECK(near(std::strtof(material.at("baseColorFactor").at(std::size_t{0}).plain.c_str(), nullptr), 0.5f * 128.0f / 255.0f));
    CHECK(material.at("baseColorTexture").at("index").whole() == 0);

    // Neither keeps OpenRAC's mark, which would have the prop's glow painted black.
    for (std::size_t i = 0; i < 2; ++i) CHECK(lit.primitive(i).at("attributes").find("_LIGHT_SLOT") == nullptr);
    CHECK(Read(model("a.png", true)).primitive(0).at("attributes").find("_LIGHT_SLOT") != nullptr);

    // A part keeps its own picture, corners and glow.
    Model whole(model("a.png", false));
    whole.add(Model(model("b.png", true)));
    CHECK(Read(whole.glb()).value<float>(Read(whole.glb()).primitive(1).at("attributes").at("_LIGHT_SLOT").whole(), 5) == -2.0f);
    whole.light(1.0f);
    const Read both(whole.glb());
    CHECK(both.primitives() == 3 && both.doc.at("images").size() == 2 && both.doc.at("materials").size() == 3);
    const Json& part = both.doc.at("materials").at(both.primitive(1).at("material").whole());
    const Json& texture = both.doc.at("textures").at(part.at("pbrMetallicRoughness").at("baseColorTexture").at("index").whole());
    CHECK(both.doc.at("images").at(texture.at("source").whole()).at("uri").plain == "\"b.png\"");
    CHECK(both.value<std::uint32_t>(both.primitive(2).at("indices").whole(), 2) == 5);

    CHECK(throws([&] { whole.add(Model(model("c.png", true, 2))); }));  // other joints
    const Bytes good = model("a.png", true);
    for (std::size_t size = 0; size < good.size(); size += 7) {
        CHECK(throws([&] { Model(Bytes(good.begin(), good.begin() + static_cast<std::ptrdiff_t>(size))).light(1.0f); }));
    }
}

// Every level's gun from made-up files in place of RAC3's.
void test_assets() {
    const fs::path folder = fs::temp_directory_path() / "ry3no_gun_test";
    fs::remove_all(folder);
    const auto give = [&](int c) {
        write_file(folder / "data/port/ntsc/level_01/mobys" / ("moby_" + std::to_string(c) + ".glb"), model("../textures/t.png", true));
    };
    write_file(folder / "data/port/ntsc/level_01/textures/t.png", {1});
    give(7649);
    const auto read = [&] { return ry3no::rac3_assets(folder / "data", folder / "mod", [](const std::string&) {}); };
    // V5's alone, while the other's parts are missing.
    ry3no::Assets a = read();
    CHECK(a.guns.size() == 5 && a.guns[0].model.empty() && a.guns[3].model.empty() && !a.guns[4].model.empty());
    for (int c : {6257, 200112, 200113, 200114}) give(c);
    a = read();
    for (std::size_t level = 0; level < 5; ++level) {
        const Read gun(read_file(folder / "mod" / a.guns[level].model));
        // Each piece is a dark and a glowing half, held as two models.
        CHECK(gun.primitives() == (level == 4 ? 1 : level + 1));
        const Read glow(read_file(folder / "mod" / a.guns[level].glow)), whole(read_file(folder / "mod" / a.guns[level].whole));
        CHECK(glow.primitives() == gun.primitives() && whole.primitives() == 2 * gun.primitives());
        for (std::size_t i = 0; i < gun.primitives(); ++i) {
            CHECK(gun.primitive(i).at("attributes").find("COLOR_0") == nullptr);
            CHECK(glow.primitive(i).at("attributes").find("COLOR_0") != nullptr);
        }
    }
    const orw_weapon_desc d = ry3no::describe(BalanceMode::Rac2, a);
    CHECK(d.model_source == nullptr && d.level_model_source[4] == a.guns[4].model && d.level_model_scale[4] == a.guns[4].scale);
    CHECK(near(d.level_model_scale[0], 0.0494892f) && d.level_model_source[5] == nullptr);
    CHECK(d.menu_model_source == a.guns[0].whole && d.icon_picture == a.icon && d.level_menu_picture[4] == a.pictures[4]);
    const ry3no::Assets own = ry3no::own_assets();
    const orw_weapon_desc plain = ry3no::describe(BalanceMode::Rac2, own);
    CHECK(plain.level_model_source[0] == nullptr && plain.menu_model_source == nullptr);
    CHECK(std::string(plain.icon_picture) == "assets/ry3no_icon.png");
    fs::remove_all(folder);
}

void test_keep() {
    Model gun(model("a.png", true)), dark(model("a.png", false));
    gun.light(Model::kBrightest), dark.light(Model::kBrightest);
    Model body = gun;
    CHECK(body.keep(false) && gun.keep(true) && !dark.keep(true));
    const Read rest(body.glb()), glow(gun.glb());
    CHECK(rest.primitives() == 1 && rest.value<std::uint32_t>(rest.primitive(0).at("indices").whole(), 0) == 0);
    CHECK(glow.primitives() == 1 && glow.value<std::uint32_t>(glow.primitive(0).at("indices").whole(), 0) == 3);
    // Chrome, a mesh of its own, goes with the body alone.
    const Bytes plain = model("a.png", true);
    std::string text(plain.begin() + 20, plain.begin() + 20 + static_cast<std::ptrdiff_t>(plain[12] | plain[13] << 8));
    const std::string joint = R"({"name":"joint_000"})", more = joint + R"(,{"name":"gun","mesh":0,"skin":0},{"name":"gun_metal","mesh":1,"skin":0})";
    text.replace(text.find(joint), joint.size(), more);
    while (text.size() % 4 != 0) text += ' ';
    Bytes chrome(plain.begin(), plain.begin() + 12);
    put(chrome, static_cast<std::uint32_t>(text.size())), put(chrome, 0x4E4F534Au);
    chrome.insert(chrome.end(), text.begin(), text.end());
    chrome.insert(chrome.end(), plain.end() - 56, plain.end());
    Model shiny(chrome);
    shiny.light(Model::kBrightest);
    Model lights = shiny;
    CHECK(shiny.keep(false) && lights.keep(true));
    const Read with(shiny.glb()), without(lights.glb());
    CHECK(with.doc.at("nodes").at(2).find("mesh") != nullptr && without.doc.at("nodes").at(2).find("mesh") == nullptr);
    CHECK(without.doc.at("nodes").at(2).find("skin") == nullptr && without.doc.at("nodes").at(1).find("mesh") != nullptr);
    // As bright as OpenRAC goes: the prop's tint alone says how bright it is.
    const Json& material = glow.doc.at("materials").at(glow.primitive(0).at("material").whole()).at("pbrMetallicRoughness");
    CHECK(near(std::strtof(material.at("baseColorFactor").at(std::size_t{0}).plain.c_str(), nullptr), 1.0f));
}

void test_glow() {
    for (const bool pal : {false, true}) {
        ry3no::GunGlow glow(pal);
        const int wait = pal ? 19 : 23, rate = pal ? 50 : 60;
        CHECK(glow.tick(0) == 120.0f && glow.tick(wait - 1) == 120.0f);
        float low = 1e9f, high = 0.0f, before = glow.tick(wait);
        CHECK(before > 111.0f && before < 115.0f);  // the middle, and rising
        std::vector<int> crossed;
        for (int i = 0; i < 20 * rate; ++i) {
            const float now = glow.tick(wait + i);
            low = std::min(low, now), high = std::max(high, now);
            if (before < 111.0f && now >= 111.0f) crossed.push_back(i);
            CHECK(std::fabs(now - before) < 4.0f);
            before = now;
        }
        CHECK(low >= 47.0f && low < 47.2f && high <= 175.0f && high > 174.8f);
        // Every 2.57 seconds on either disc.
        const float period = static_cast<float>(crossed.back() - crossed.front()) / static_cast<float>(crossed.size() - 1) / static_cast<float>(rate);
        CHECK(std::fabs(period - 2.5714f) < 0.01f);
    }
}

void test_rumble() {
    Rumble rumble;
    CHECK(rumble.tick().large == 0 && ry3no::rumble_ticks(false) == 10 && ry3no::rumble_ticks(true) == 8);
    int on = 0;
    for (int volley = 0; volley < 10; ++volley) {
        rumble.start(ry3no::kRumble, 10);
        for (int i = 0; i < 10; ++i) {
            const Rumble::Motors m = rumble.tick();
            CHECK(m.large == 210);
            on += m.small;
        }
        const Rumble::Motors after = rumble.tick();
        CHECK(after.large == 0 && !after.small);
    }
    CHECK(on == 82);  // 210 of 255
    rumble.start(210, 10);
    rumble.stop();
    CHECK(rumble.tick().large == 0);
}

void test_motion() {
    const ry3no::Gun gun = ry3no::own_assets().guns[0];
    for (const bool pal : {false, true}) {
        const float tick = pal ? 1.0f / 50.0f : 1.0f / 60.0f;
        ry3no::GunMotion motion(pal);
        CHECK(motion.tick(gun, tick, 0.1f).clip == 0);  // unfolds as he draws it
        CHECK(motion.tick(gun, tick, 1.0f).clip == 1 && !motion.lit());
        motion.fired();
        int recoil = 0, light = 0;
        float most = 0.0f, last = 1.0f;
        for (int i = 0; i < 60; ++i) {
            const auto pose = motion.tick(gun, tick, 1.0f);
            if (pose.clip == 2) {
                CHECK(near(pose.seconds, static_cast<float>(recoil) * tick) && light == 0 && !motion.lit());
                ++recoil;
            }
            if (motion.lit()) {
                ++light;
                last = motion.brightness();
                if (last > most) most = last;
            }
        }
        CHECK(recoil == (pal ? 14 : 16) && light == (pal ? 12 : 15));
        CHECK(near(most, 1.0f) && near(last, pal ? 0.1f : 1.0f / 12.0f));
        motion.fired();
        motion.put_away();
        CHECK(motion.tick(gun, tick, 1.0f).clip == 1 && !motion.lit());
    }
}
}  // namespace

int main() {
    test_json();
    test_models();
    test_assets();
    test_keep();
    test_glow();
    test_rumble();
    test_motion();
    return report();
}
