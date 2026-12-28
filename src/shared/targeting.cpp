// SPDX-License-Identifier: GPL-3.0-or-later
#include "shared/targeting.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace rac3 {

namespace {
float yaw(Vec v) { return std::atan2(v.y, v.x); }
float pitch(Vec v) { return std::atan2(v.z, std::hypot(v.x, v.y)); }
float between(float a, float b) { return std::fabs(std::remainder(a - b, 2.0f * 3.14159265f)); }
}  // namespace

std::vector<Candidate> pick_targets(Vec from, Vec direction, const Cone& cone, const std::vector<Candidate>& candidates,
                                    std::size_t most, const std::function<bool(const Candidate&)>& sees) {
    std::vector<std::pair<float, Candidate>> found;
    for (const Candidate& c : candidates) {
        const Vec to = c.aim - from;
        const float distance = length(to);
        if (!(distance >= 0.1f && distance <= cone.range)) continue;
        const float left = 1.0f - distance / cone.range;
        const float limit = cone.far + (cone.near - cone.far) * left * left * left;
        const float limit_up = cone.far_up > 0.0f ? cone.far_up + (cone.near_up - cone.far_up) * left * left * left : limit;
        const float sideways = between(yaw(to), yaw(direction)), up = between(pitch(to), pitch(direction));
        if ((!cone.all_round && sideways >= limit) || up >= limit_up) continue;
        float score = sideways * 3.0f + up * 0.2f * distance + distance * 0.1f;
        if (c.breakable) score *= cone.range * 0.8f;
        found.push_back({score, c});
    }
    std::stable_sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    const auto best = std::find_if(found.begin(), found.end(), [&](const auto& f) { return sees(f.second); });
    std::vector<Candidate> targets;
    for (auto it = best; it != found.end() && targets.size() < most; ++it) targets.push_back(it->second);
    return targets;
}

}  // namespace rac3
