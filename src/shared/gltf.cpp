// SPDX-License-Identifier: GPL-3.0-or-later
#include "shared/gltf.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>

namespace rac3 {

namespace {
[[noreturn]] void fail(const std::string& why) { throw std::runtime_error(why); }

constexpr int kShort = 5122, kFloat = 5126, kUint = 5125;
constexpr std::uint32_t kMagic = 0x46546C67, kJsonChunk = 0x4E4F534A, kDataChunk = 0x004E4942;
// A glowing vertex's light slot in OpenRAC's export (extractor/moby_class.py).
constexpr float kGlowSlot = -2.0f;
// OpenRAC multiplies a vertex's colour by the light on it and stops at 255/128 (mesh.vert). This much
// colour gets there in all but the darkest light, and the material brings it down to what is asked.
constexpr float kFlood = 8.0f, kMost = Model::kBrightest;

class Parser {
public:
    explicit Parser(const std::string& text) : m_text(text) {}

    Json whole() {
        Json v = value(0);
        space();
        if (m_at != m_text.size()) fail("a model's description goes on after its end");
        return v;
    }

private:
    void space() {
        while (m_at < m_text.size() && std::strchr(" \t\r\n", m_text[m_at]) != nullptr) ++m_at;
    }
    char next() {
        space();
        if (m_at >= m_text.size()) fail("a model's description ends too early");
        return m_text[m_at];
    }
    void expect(char c) {
        if (next() != c) fail(std::string("a model's description lacks a ") + c);
        ++m_at;
    }
    std::string string() {
        const std::size_t from = m_at;
        expect('"');
        while (m_at < m_text.size() && m_text[m_at] != '"') m_at += m_text[m_at] == '\\' ? 2 : 1;
        if (m_at >= m_text.size()) fail("a model's description ends too early");
        ++m_at;
        return m_text.substr(m_text.find('"', from), m_at - m_text.find('"', from));
    }
    Json value(int depth) {
        if (depth > 32) fail("a model's description goes too deep");
        Json v;
        const char c = next();
        if (c == '{' || c == '[') {
            const char close = c == '{' ? '}' : ']';
            v.kind = c == '{' ? Json::Kind::Object : Json::Kind::Array;
            ++m_at;
            if (next() == close) {
                ++m_at;
                return v;
            }
            for (;;) {
                std::string name;
                if (c == '{') {
                    next();
                    name = string();
                    name = name.substr(1, name.size() - 2);
                    expect(':');
                }
                v.members.emplace_back(std::move(name), value(depth + 1));
                if (next() == close) break;
                expect(',');
            }
            ++m_at;
        } else if (c == '"') {
            v.plain = string();
        } else {
            const std::size_t from = m_at;
            while (m_at < m_text.size() && std::strchr(",]} \t\r\n", m_text[m_at]) == nullptr) ++m_at;
            v.plain = m_text.substr(from, m_at - from);
            if (v.plain.empty()) fail("a model's description lacks a value");
        }
        return v;
    }

    const std::string& m_text;
    std::size_t m_at = 0;
};

template <class T>
T get(const Bytes& data, std::size_t at) {
    T value;
    if (at + sizeof value > data.size()) fail("a model ends too early");
    std::memcpy(&value, data.data() + at, sizeof value);
    return value;
}

template <class T>
void put(Bytes& data, const T& value) {
    const auto* from = reinterpret_cast<const std::uint8_t*>(&value);
    data.insert(data.end(), from, from + sizeof value);
}

void pad(Bytes& data) { data.resize((data.size() + 3) / 4 * 4, 0); }

// Whether light() made it.
bool lit(const Json& primitive) { return primitive.at("attributes").find("COLOR_0") != nullptr; }

// Adds `by` to the index `name` of `object`, if it has one.
void move(Json& object, const char* name, std::size_t by) {
    if (object.find(name) != nullptr) object[name] = Json::number(static_cast<double>(object.at(name).whole() + by));
}
}  // namespace

Json Json::parse(const std::string& text) { return Parser(text).whole(); }

Json Json::number(double value) {
    char text[32];
    std::snprintf(text, sizeof text, "%.9g", value);
    Json v;
    v.plain = text;
    return v;
}

Json Json::list(std::vector<Json> items) {
    Json v;
    v.kind = Kind::Array;
    for (Json& i : items) v.push(std::move(i));
    return v;
}

std::string Json::text() const {
    if (kind == Kind::Plain) return plain;
    std::string out(1, kind == Kind::Object ? '{' : '[');
    for (const auto& [name, value] : members) {
        if (out.size() > 1) out += ',';
        if (kind == Kind::Object) out += '"' + name + "\":";
        out += value.text();
    }
    return out + (kind == Kind::Object ? '}' : ']');
}

const Json* Json::find(const std::string& name) const {
    for (const auto& m : members) {
        if (m.first == name) return &m.second;
    }
    return nullptr;
}

const Json& Json::at(const std::string& name) const {
    const Json* found = find(name);
    if (found == nullptr) fail("a model has no \"" + name + "\"");
    return *found;
}

const Json& Json::at(std::size_t index) const {
    if (index >= members.size()) fail("a model names something it does not have");
    return members[index].second;
}

Json& Json::operator[](const std::string& name) {
    for (auto& m : members) {
        if (m.first == name) return m.second;
    }
    if (members.empty()) kind = Kind::Object;
    members.emplace_back(name, Json{});
    return members.back().second;
}

std::size_t Json::whole() const {
    char* end = nullptr;
    const double v = std::strtod(plain.c_str(), &end);
    if (kind != Kind::Plain || end == plain.c_str() || *end != 0 || !(v >= 0.0 && v < 4294967296.0)) fail("a model has \"" + plain + "\" for a number");
    return static_cast<std::size_t>(v);
}

std::size_t Json::push(Json item) {
    if (members.empty()) kind = Kind::Array;
    members.emplace_back(std::string(), std::move(item));
    return members.size() - 1;
}

Model::Model(const Bytes& glb) {
    if (get<std::uint32_t>(glb, 0) != kMagic || get<std::uint32_t>(glb, 16) != kJsonChunk) fail("a model is no .glb");
    const std::size_t length = get<std::uint32_t>(glb, 12);
    if (length > glb.size() - 20) fail("a model ends too early");
    m_doc = Json::parse(std::string(glb.begin() + 20, glb.begin() + 20 + static_cast<std::ptrdiff_t>(length)));
    const std::size_t data = 20 + length;
    const std::size_t size = get<std::uint32_t>(glb, data);
    if (get<std::uint32_t>(glb, data + 4) != kDataChunk || size > glb.size() - data - 8) fail("a model has no data");
    m_data.assign(glb.begin() + static_cast<std::ptrdiff_t>(data + 8), glb.begin() + static_cast<std::ptrdiff_t>(data + 8 + size));
}

Bytes Model::glb() const {
    Json doc = m_doc;
    Bytes data = m_data;
    pad(data);
    Json buffer;
    buffer["byteLength"] = Json::number(static_cast<double>(data.size()));
    doc["buffers"] = Json::list({buffer});
    std::string text = doc.text();
    text.resize((text.size() + 3) / 4 * 4, ' ');
    Bytes out;
    put(out, kMagic), put(out, std::uint32_t{2}), put(out, static_cast<std::uint32_t>(28 + text.size() + data.size()));
    put(out, static_cast<std::uint32_t>(text.size())), put(out, kJsonChunk);
    out.insert(out.end(), text.begin(), text.end());
    put(out, static_cast<std::uint32_t>(data.size())), put(out, kDataChunk);
    out.insert(out.end(), data.begin(), data.end());
    return out;
}

Json& Model::primitives() {
    m_doc.at("meshes").at(std::size_t{0}).at("primitives");
    return m_doc["meshes"].members[0].second["primitives"];
}

const std::uint8_t* Model::data(std::size_t accessor, std::size_t size, int type, std::size_t& count,
                                std::size_t& stride) const {
    const Json& a = m_doc.at("accessors").at(accessor);
    const Json& v = m_doc.at("bufferViews").at(a.at("bufferView").whole());
    if (a.at("componentType").whole() != static_cast<std::size_t>(type)) fail("a model has another kind of number");
    count = a.at("count").whole();
    stride = v.find("byteStride") != nullptr ? v.at("byteStride").whole() : size;
    const std::size_t from = (v.find("byteOffset") != nullptr ? v.at("byteOffset").whole() : 0) +
                             (a.find("byteOffset") != nullptr ? a.at("byteOffset").whole() : 0);
    if (from > m_data.size() || (count > 0 && (count - 1) * stride + size > m_data.size() - from)) fail("a model ends too early");
    return m_data.data() + from;
}

std::vector<float> Model::numbers(std::size_t accessor, std::size_t each) const {
    std::size_t count = 0, stride = 0;
    const std::uint8_t* from = data(accessor, each * 4, kFloat, count, stride);
    std::vector<float> out(count * each);
    for (std::size_t i = 0; i < count; ++i) std::memcpy(&out[i * each], from + i * stride, each * 4);
    return out;
}

std::vector<std::uint32_t> Model::indices(std::size_t accessor) const {
    std::size_t count = 0, stride = 0;
    const std::uint8_t* from = data(accessor, 4, kUint, count, stride);
    std::vector<std::uint32_t> out(count);
    for (std::size_t i = 0; i < count; ++i) std::memcpy(&out[i], from + i * stride, 4);
    return out;
}

std::size_t Model::add_accessor(const Bytes& data, std::size_t count, int type, const char* shape) {
    pad(m_data);
    Json view, accessor;
    view["buffer"] = Json::number(0);
    view["byteOffset"] = Json::number(static_cast<double>(m_data.size()));
    view["byteLength"] = Json::number(static_cast<double>(data.size()));
    m_data.insert(m_data.end(), data.begin(), data.end());
    accessor["bufferView"] = Json::number(static_cast<double>(m_doc["bufferViews"].push(view)));
    accessor["componentType"] = Json::number(type);
    accessor["count"] = Json::number(static_cast<double>(count));
    accessor["type"].plain = '"' + std::string(shape) + '"';
    return m_doc["accessors"].push(accessor);
}

void Model::add(const Model& part) {
    const auto joints = [](const Json& doc) { return doc.at("skins").at(std::size_t{0}).at("joints").size(); };
    if (joints(m_doc) != joints(part.m_doc)) fail("a model's part has other joints");
    pad(m_data);
    const std::size_t from = m_data.size();
    m_data.insert(m_data.end(), part.m_data.begin(), part.m_data.end());
    // Each list goes behind this model's own, and what points into it moves by as much.
    const auto append = [&](const char* list, auto change) {
        const Json* const ours = m_doc.find(list);
        const std::size_t first = ours != nullptr ? ours->size() : 0;
        if (const Json* theirs = part.m_doc.find(list)) {
            for (const auto& member : theirs->members) {
                Json item = member.second;
                change(item);
                m_doc[list].push(std::move(item));
            }
        }
        return first;
    };
    const std::size_t views = append("bufferViews", [&](Json& v) {
        if (v.find("byteOffset") == nullptr) v["byteOffset"] = Json::number(0);
        move(v, "byteOffset", from);
    });
    const std::size_t accessors = append("accessors", [&](Json& a) { move(a, "bufferView", views); });
    const std::size_t images = append("images", [](Json&) {});
    const std::size_t samplers = append("samplers", [](Json&) {});
    const std::size_t textures = append("textures", [&](Json& t) { move(t, "source", images), move(t, "sampler", samplers); });
    const std::size_t materials = append("materials", [&](Json& m) {
        if (m.find("pbrMetallicRoughness") == nullptr) return;
        Json& surface = m["pbrMetallicRoughness"];
        if (surface.find("baseColorTexture") != nullptr) move(surface["baseColorTexture"], "index", textures);
    });
    for (const auto& member : part.m_doc.at("meshes").at(std::size_t{0}).at("primitives").members) {
        Json p = member.second;
        move(p, "indices", accessors);
        move(p, "material", materials);
        for (auto& a : p["attributes"].members) a.second = Json::number(static_cast<double>(a.second.whole() + accessors));
        primitives().push(std::move(p));
    }
}

void Model::light(float level) {
    const std::size_t count = primitives().size();
    for (std::size_t i = 0; i < count; ++i) {
        const Json p = primitives().at(i);
        const Json* const slots = p.at("attributes").find("_LIGHT_SLOT");
        if (slots == nullptr || p.find("indices") == nullptr) continue;
        const std::vector<float> slot = numbers(slots->whole());
        const std::vector<std::uint32_t> corners = indices(p.at("indices").whole());
        Bytes dark, bright;
        for (std::size_t c = 0; c + 2 < corners.size(); c += 3) {
            bool glows = true;
            for (std::size_t k = 0; k < 3; ++k) {
                if (corners[c + k] >= slot.size()) fail("a model names a vertex it does not have");
                glows = glows && slot[corners[c + k]] == kGlowSlot;
            }
            for (std::size_t k = 0; k < 3; ++k) put(glows ? bright : dark, corners[c + k]);
        }
        if (bright.empty()) continue;
        Json plain = p;
        auto& marks = plain["attributes"].members;
        marks.erase(std::remove_if(marks.begin(), marks.end(), [](const auto& a) { return a.first == "_LIGHT_SLOT"; }), marks.end());

        const std::size_t material = p.at("material").whole();
        Json lit = m_doc.at("materials").at(material);
        lit["name"].plain = "\"glow_" + std::to_string(material) + '"';
        const Json shade = Json::number(level / kMost);
        lit["pbrMetallicRoughness"]["baseColorFactor"] = Json::list({shade, shade, shade, Json::number(1)});
        Bytes colours;
        for (std::size_t v = 0; v < slot.size() * 3; ++v) put(colours, kFlood);

        Json glow = plain;
        glow["indices"] = Json::number(static_cast<double>(add_accessor(bright, bright.size() / 4, kUint, "SCALAR")));
        glow["attributes"]["COLOR_0"] = Json::number(static_cast<double>(add_accessor(colours, slot.size(), kFloat, "VEC3")));
        glow["material"] = Json::number(static_cast<double>(m_doc["materials"].push(lit)));
        if (dark.empty()) {
            primitives().members[i].second = glow;
        } else {
            const std::size_t rest = add_accessor(dark, dark.size() / 4, kUint, "SCALAR");
            plain["indices"] = Json::number(static_cast<double>(rest));
            primitives().members[i].second = plain;
            primitives().push(glow);
        }
    }
}

bool Model::keep(bool glowing) {
    auto& all = primitives().members;
    all.erase(std::remove_if(all.begin(), all.end(), [&](const auto& p) { return lit(p.second) != glowing; }), all.end());
    if (glowing && m_doc.find("nodes") != nullptr) {
        for (auto& [name, node] : m_doc["nodes"].members) {
            const Json* const mesh = node.find("mesh");
            if (mesh == nullptr || mesh->whole() == 0) continue;
            auto& of = node.members;
            of.erase(std::remove_if(of.begin(), of.end(), [](const auto& m) { return m.first == "mesh" || m.first == "skin"; }), of.end());
        }
    }
    return !all.empty();
}

std::vector<float> Model::keys(std::size_t accessor, std::size_t each) const {
    if (m_doc.at("accessors").at(accessor).at("componentType").whole() != static_cast<std::size_t>(kShort)) return numbers(accessor, each);
    std::size_t count = 0, stride = 0;
    const std::uint8_t* from = data(accessor, each * 2, kShort, count, stride);
    std::vector<float> out;
    for (std::size_t i = 0; i < count; ++i) {
        for (std::size_t k = 0; k < each; ++k) {
            std::int16_t value = 0;
            std::memcpy(&value, from + i * stride + k * 2, 2);
            out.push_back(std::max(static_cast<float>(value) / 32767.0f, -1.0f));
        }
    }
    return out;
}

std::vector<Vec> Model::track(std::size_t clip, std::size_t joint, const std::vector<float>& seconds) const {
    struct Channel {
        std::vector<float> times, values;
    };
    struct Link {
        Channel translation, rotation, scale;
    };
    const Json& nodes = m_doc.at("nodes");
    std::vector<std::size_t> parent(nodes.size(), nodes.size());
    for (std::size_t n = 0; n < nodes.size(); ++n) {
        const Json* const children = nodes.at(n).find("children");
        for (std::size_t i = 0; children != nullptr && i < children->size(); ++i) {
            if (children->at(i).whole() >= nodes.size()) fail("a model names a part it does not have");
            parent[children->at(i).whole()] = n;
        }
    }
    // From the joint to the first of its chain.
    std::vector<std::size_t> chain;
    for (std::size_t n = m_doc.at("skins").at(std::size_t{0}).at("joints").at(joint).whole(); n < nodes.size(); n = parent[n]) {
        if (chain.size() > nodes.size()) fail("a model's parts hang on each other");
        chain.push_back(n);
    }
    const auto still = [&](std::size_t node, const char* what, std::vector<float> otherwise) {
        if (const Json* const own = nodes.at(node).find(what)) {
            for (std::size_t i = 0; i < otherwise.size(); ++i) otherwise[i] = std::strtof(own->at(i).plain.c_str(), nullptr);
        }
        return Channel{{0.0f}, std::move(otherwise)};
    };
    std::vector<Link> links;
    for (const std::size_t n : chain) {
        links.push_back({still(n, "translation", {0.0f, 0.0f, 0.0f}), still(n, "rotation", {0.0f, 0.0f, 0.0f, 1.0f}), still(n, "scale", {1.0f, 1.0f, 1.0f})});
    }
    const Json& movement = m_doc.at("animations").at(clip);
    for (const auto& member : movement.at("channels").members) {
        const Json& target = member.second.at("target");
        const auto at = std::find(chain.begin(), chain.end(), target.at("node").whole());
        if (at == chain.end()) continue;
        const Json& sampler = movement.at("samplers").at(member.second.at("sampler").whole());
        const std::string path = target.at("path").plain;
        Link& link = links[static_cast<std::size_t>(at - chain.begin())];
        const bool turns = path == "\"rotation\"";
        Channel now = {numbers(sampler.at("input").whole()), keys(sampler.at("output").whole(), turns ? 4 : 3)};
        if (now.times.empty() || now.values.size() != now.times.size() * (turns ? 4U : 3U)) fail("a model's movement has missing places");
        (turns ? link.rotation : path == "\"scale\"" ? link.scale : link.translation) = std::move(now);
    }
    const auto value = [](const Channel& c, std::size_t each, float time) {
        const auto after = static_cast<std::size_t>(std::upper_bound(c.times.begin(), c.times.end(), time) - c.times.begin());
        const std::size_t to = std::min(after, c.times.size() - 1), from = after == 0 ? 0 : after - 1;
        const float span = c.times[to] - c.times[from], t = span > 0.0f ? (time - c.times[from]) / span : 0.0f;
        std::array<float, 4> out{};
        float along = 0.0f;
        for (std::size_t i = 0; i < each; ++i) along += c.values[from * each + i] * c.values[to * each + i];
        // The shorter way round.
        const float side = each == 4 && along < 0.0f ? -1.0f : 1.0f;
        for (std::size_t i = 0; i < each; ++i) out[i] = c.values[from * each + i] * (1.0f - t) + c.values[to * each + i] * t * side;
        return out;
    };
    std::vector<Vec> places;
    for (const float time : seconds) {
        Vec at;
        for (const Link& link : links) {
            const auto move = value(link.translation, 3, time), size = value(link.scale, 3, time), turn = value(link.rotation, 4, time);
            at = {at.x * size[0], at.y * size[1], at.z * size[2]};
            const float n = std::sqrt(turn[0] * turn[0] + turn[1] * turn[1] + turn[2] * turn[2] + turn[3] * turn[3]);
            if (n > 0.0f) {
                const Vec axis = Vec{turn[0], turn[1], turn[2]} * (1.0f / n);
                at = at + cross(axis, cross(axis, at) + at * (turn[3] / n)) * 2.0f;
            }
            at = at + Vec{move[0], move[1], move[2]};
        }
        places.push_back(at);
    }
    return places;
}

std::vector<Face> Model::faces() const {
    std::vector<Face> out;
    for (const auto& member : m_doc.at("meshes").at(std::size_t{0}).at("primitives").members) {
        const Json& p = member.second;
        const std::vector<float> places = numbers(p.at("attributes").at("POSITION").whole(), 3);
        const std::vector<float> uvs = numbers(p.at("attributes").at("TEXCOORD_0").whole(), 2);
        const Json& surface = m_doc.at("materials").at(p.at("material").whole()).at("pbrMetallicRoughness");
        const Json& texture = m_doc.at("textures").at(surface.at("baseColorTexture").at("index").whole());
        const std::string quoted = m_doc.at("images").at(texture.at("source").whole()).at("uri").plain;
        Face f;
        f.picture = quoted.substr(1, quoted.size() - 2);
        f.glows = lit(p);
        if (const Json* shade = surface.find("baseColorFactor")) {
            f.brightness = std::strtof(shade->at(std::size_t{0}).plain.c_str(), nullptr) * (f.glows ? kMost : 1.0f);
        }
        const std::vector<std::uint32_t> corners = indices(p.at("indices").whole());
        for (std::size_t c = 0; c + 2 < corners.size(); c += 3) {
            for (std::size_t k = 0; k < 3; ++k) {
                const std::size_t v = corners[c + k];
                if (v >= places.size() / 3 || v >= uvs.size() / 2) fail("a model names a vertex it does not have");
                f.corners[k] = {{places[v * 3], places[v * 3 + 1], places[v * 3 + 2]}, {uvs[v * 2], uvs[v * 2 + 1]}};
            }
            out.push_back(f);
        }
    }
    return out;
}

}  // namespace rac3
