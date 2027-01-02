// SPDX-License-Identifier: GPL-3.0-or-later
// Changes a model (.glb) that OpenRAC exported: puts another one's mesh on it, and lights the parts
// that glow. Whatever it does not know it keeps. No engine calls here. Everything throws
// std::runtime_error when a file is not what it expects.
#pragma once

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "shared/rac3_data.hpp"
#include "shared/vec.hpp"

namespace rac3 {

// A JSON value. Numbers and strings are kept as they are written.
struct Json {
    enum class Kind { Plain, Array, Object };  // Plain: a number, a string with its quotes, true, false or null
    Kind kind = Kind::Plain;
    std::string plain = "null";
    std::vector<std::pair<std::string, Json>> members;  // an array's have no name

    static Json parse(const std::string& text);
    static Json number(double value);
    static Json list(std::vector<Json> items);
    std::string text() const;

    const Json* find(const std::string& name) const;  // null when it is not there
    const Json& at(const std::string& name) const;
    const Json& at(std::size_t index) const;
    Json& operator[](const std::string& name);  // made when it is not there
    std::size_t size() const { return members.size(); }
    std::size_t whole() const;  // as an index or a count
    std::size_t push(Json item);  // its place
};

// One triangle, in the model's own axes and at rest.
struct Face {
    struct Corner {
        Vec place;
        float uv[2] = {0.0f, 0.0f};
    };
    Corner corners[3];
    std::string picture;  // beside the model
    bool glows = false;   // drawn at `brightness`, whatever the light (Model::light)
    float brightness = 1.0f;
};

class Model {
public:
    explicit Model(const Bytes& glb);
    Bytes glb() const;

    // Puts `part`'s mesh on this model's. It must have the same joints.
    void add(const Model& part);

    // Has the vertices OpenRAC marks as glowing drawn at `level` (1: as the picture is), whatever
    // the light. The mark is taken off: OpenRAC paints a prop's marked vertices in a glow colour a mod
    // cannot set, which is black.
    void light(float level);
    static constexpr float kBrightest = 255.0f / 128.0f;  // the most `level` can be

    // After light(): leaves only what glows, or only the rest. Returns whether there is any. A second
    // mesh, which is what shines like chrome, counts as the rest. Nothing else here changes or shows it.
    bool keep(bool glowing);

    std::vector<Face> faces() const;

    // Where joint `joint` is at each of these seconds of movement `clip`, in the model's own axes.
    std::vector<Vec> track(std::size_t clip, std::size_t joint, const std::vector<float>& seconds) const;

private:
    Json& primitives();
    std::vector<float> numbers(std::size_t accessor, std::size_t each = 1) const;  // `each` a vertex
    std::vector<std::uint32_t> indices(std::size_t accessor) const;
    // A movement's values: numbers, or a quaternion's parts as OpenRAC writes them.
    std::vector<float> keys(std::size_t accessor, std::size_t each) const;
    const std::uint8_t* data(std::size_t accessor, std::size_t size, int type, std::size_t& count, std::size_t& stride) const;
    std::size_t add_accessor(const Bytes& data, std::size_t count, int type, const char* shape);

    Json m_doc;
    Bytes m_data;
};

}  // namespace rac3
