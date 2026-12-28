// SPDX-License-Identifier: GPL-3.0-or-later
// Which targets a gun picks, and in which order.
#include "check.hpp"

#include <cmath>
#include <vector>

#include "shared/targeting.hpp"

using rac3::Candidate;
using rac3::Vec;

namespace {

constexpr float kDegree = 3.14159265f / 180.0f;
constexpr Vec kGun = {500, 500, 100};
const rac3::Cone kCone = {48, 45 * kDegree, 25 * kDegree};

// `degrees` to the left and `up` degrees up, seen from the gun, which points along `heading`.
Candidate at(int slot, float distance, float degrees, float up = 0, bool breakable = false, float heading = 0) {
    const float yaw = (heading + degrees) * kDegree, pitch = up * kDegree;
    const Vec to = {std::cos(pitch) * std::cos(yaw), std::cos(pitch) * std::sin(yaw), std::sin(pitch)};
    return {{slot, 1}, kGun + to * distance, 1, breakable};
}

std::vector<int> pick(const std::vector<Candidate>& all, std::vector<int> hidden = {}, std::size_t most = 8,
                      Vec direction = {1, 0, 0}) {
    const auto sees = [&hidden](const Candidate& c) {
        for (const int slot : hidden) {
            if (slot == c.target.slot) return false;
        }
        return true;
    };
    std::vector<int> slots;
    for (const Candidate& c : rac3::pick_targets(kGun, direction, kCone, all, most, sees)) {
        slots.push_back(c.target.slot);
    }
    return slots;
}

}  // namespace

int main() {
    using Slots = std::vector<int>;
    CHECK(pick({}).empty());
    // The range, and a cone that narrows from 45 degrees to 25, sideways and up alike.
    CHECK((pick({at(1, 47.9f, 0), at(2, 48.1f, 0)}) == Slots{1}));
    CHECK((pick({at(1, 1, 43), at(2, 1, 46), at(3, 1, -43)}) == Slots{1, 3}));
    CHECK((pick({at(1, 47, 24), at(2, 47, 27), at(3, 47, 0, 24), at(4, 47, 0, -27)}) == Slots{1, 3}));
    CHECK(pick({at(1, 10, 180)}).empty());
    // Straight ahead before the side, near before far, breakables last.
    CHECK((pick({at(1, 10, 20), at(2, 30, 0), at(3, 10, 0), at(4, 5, 0, 0, true)}) == Slots{3, 1, 2, 4}));
    CHECK((pick({at(1, 10, 20), at(2, 30, 0), at(3, 10, 0)}, {}, 2) == Slots{3, 1}));
    // The best must be in sight. The ones after it need not be.
    CHECK((pick({at(1, 10, 0), at(2, 20, 0), at(3, 30, 0)}, {1, 3}) == Slots{2, 3}));
    CHECK(pick({at(1, 10, 0), at(2, 20, 0)}, {1, 2}).empty());
    // Across the half turn, where the angle starts again.
    CHECK((pick({at(1, 10, 5, 0, false, 178), at(2, 10, 60, 0, false, 178)}, {}, 8, {-1, 0, 0}) == Slots{1}));
    // All round: any way sideways, still not straight up.
    const rac3::Cone round = {60, 80 * kDegree, 80 * kDegree, true};
    const auto seen = [](const Candidate&) { return true; };
    const std::vector<Candidate> about = {at(1, 59, 180), at(2, 10, 90, 79), at(3, 10, 0, 81), at(4, 61, 0)};
    CHECK(rac3::pick_targets(kGun, {1, 0, 0}, round, about, 32, seen).size() == 2);
    return report();
}
