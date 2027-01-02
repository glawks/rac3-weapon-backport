// SPDX-License-Identifier: GPL-3.0-or-later
// Where a thrown shot will come down: RAC3's throw_landing_find. No engine calls here.
#pragma once

#include <cmath>
#include <functional>

#include "shared/vec.hpp"
#include "shared/world.hpp"

namespace rac3 {

// `velocity` and `gravity` are for a tick. The place is a little nearer to the eye than the ground, so that a mark there
// can be seen. False when it comes down nowhere near.
inline bool find_landing(Vec from, Vec velocity, float gravity, Vec eye, const std::function<bool(Vec, Vec, Contact&)>& shot, Vec& at,
                         Vec& normal) {
    Vec place = from;
    for (int i = 0; i < 300; ++i) {
        const Vec before = place;
        for (int k = 0; k < 10; ++k) {
            place = place + velocity;
            velocity.z -= gravity;
        }
        Contact contact;
        if (shot(before, place, contact)) {
            at = eye + (contact.point - eye) * 0.94f;
            normal = unit(contact.normal, {0.0f, 0.0f, 1.0f});
            return true;
        }
        if (std::fabs(from.z - place.z) > 20.0f) return false;
    }
    return false;
}

}  // namespace rac3
