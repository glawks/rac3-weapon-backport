// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cmath>

namespace rac3 {

struct Vec {
    float x = 0.0f, y = 0.0f, z = 0.0f;
};

inline Vec operator+(Vec a, Vec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec operator-(Vec a, Vec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec operator*(Vec a, float k) { return {a.x * k, a.y * k, a.z * k}; }
inline float dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec cross(Vec a, Vec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(Vec a) { return std::sqrt(dot(a, a)); }

// `a` at length 1, or `otherwise` when it has no direction.
inline Vec unit(Vec a, Vec otherwise = {1.0f, 0.0f, 0.0f}) {
    const float n = length(a);
    return n > 1e-6f ? a * (1.0f / n) : otherwise;
}

// `v` turned by `angle` radians about the unit vector `axis`.
inline Vec turned(Vec v, Vec axis, float angle) {
    const float c = std::cos(angle), s = std::sin(angle);
    return v * c + cross(axis, v) * s + axis * (dot(axis, v) * (1.0f - c));
}

// RAC3's vec_cubic: the point `t` along from `start` to `end`, bent by `bow` and `far`.
inline Vec cubic(Vec start, Vec end, Vec bow, Vec far, float t) {
    const Vec a = (far - end) - (bow - start), b = (bow - start) - a, c = end - bow;
    return ((a * t + b) * t + c) * t + start;
}

}  // namespace rac3
