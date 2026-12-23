// SPDX-License-Identifier: GPL-3.0-or-later
#include "weapons/ry3no/deaths.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace rac3::ry3no {

namespace {
constexpr int kFlareGlow = 0x35, kSmoke = 0x17, kChips = 0x61, kFlake = 0x66;  // kinds of picture
constexpr float kPerTick = 0.0004f * 25.0f / 36.0f;  // RAC3's unit of the dust's gravity, from 50 a second to 60
constexpr float kDustFrom = 0.9f;                    // it crumbles in the first tenth of the fade
constexpr int kPasses = 5;
constexpr int kFallTicks = 300, kFadeTicks = 150;
constexpr float kFar = 96.0f;  // no flames past this

// An enemy without limbs. RAC3 burns 16 places on its mesh in each tick, and makes no dust of it at all.
constexpr int kPlaces = 16;
constexpr std::size_t kBurns = 12, kSmoulders = 40;  // ticks a flame lasts, about

std::size_t flames_of(const Fading& f) { return (f.body.limbs.empty() ? kPlaces : f.body.limbs.size()) * 2; }
std::size_t flakes_of(const Fading& f) { return f.body.limbs.empty() ? kPlaces : f.body.limbs.size() * kPasses; }
}  // namespace

// Anywhere in a ball, nearer to its middle than not. Along a capsule, and up to 0.4 of its radius off
// its axis each way.
Vec Deaths::any(const Limb& limb) {
    if (limb.ball) {
        const float around = m_random.between(0.0f, 6.2831855f), up = m_random.between(0.0f, 6.2831855f);
        const Vec way = {std::cos(up) * std::cos(around), std::cos(up) * std::sin(around), std::sin(up)};
        return limb.from + way * m_random.between(0.0f, limb.radius);
    }
    const float off = limb.radius * 0.4f;
    return limb.from + (limb.to - limb.from) * m_random.between(0.0f, 1.0f) +
           Vec{m_random.between(-off, off), m_random.between(-off, off), m_random.between(-off, off)};
}

Vec Deaths::any(const Fading& f) {
    const std::vector<Vec>& points = f.body.points;
    if (points.empty()) return any(Limb{f.place + Vec{0.0f, 0.0f, 0.5f}, {}, 0.4f});
    return points[static_cast<std::size_t>(m_random.whole(0, static_cast<int>(points.size()) - 1))];
}

void Deaths::tick(float seconds, const std::vector<Fading>& fading, Vec eye, const Ground& ground) {
    std::size_t kept = 0;
    for (Ash& a : m_ash) {
        a.wait -= seconds;
        if (a.wait > seconds * 0.5f || next(a)) m_ash[kept++] = a;
    }
    m_ash.resize(kept);
    std::size_t flames = 0;
    kept = 0;
    for (Burst& b : m_flames) {
        b.wait -= seconds;
        if (b.wait <= 0.0f) continue;
        flames += b.count;
        m_flames[kept++] = b;
    }
    m_flames.resize(kept, Burst{0, 0.0f});

    // What all of them ask for in this tick, and which part of it there is room for.
    std::size_t burning = 0;
    float dust = 0.0f;
    for (const Fading& f : fading) {
        if (f.kind == kBurn && length(f.place - eye) < kFar) burning += flames_of(f) * (f.body.limbs.empty() ? kSmoulders / kBurns : 1);
        if (f.kind == kDust && f.left >= kDustFrom) {
            // With the ticks it has yet to go, so that a later one gets as much.
            dust += static_cast<float>(flakes_of(f)) * std::max(1.0f, std::floor((f.left - kDustFrom) / seconds) + 1.0f);
        }
    }
    const float room = 0.5f * static_cast<float>(kMostAsh - std::min(kMostAsh, m_ash.size()));
    const float dust_share = dust > room ? room / dust : 1.0f;
    // Each lasts 12 ticks or so.
    const float steady = static_cast<float>(kMostFlames) / static_cast<float>(kBurns);
    const float flame_share = static_cast<float>(burning) > steady ? steady / static_cast<float>(burning) : 1.0f;

    std::size_t made = 0, slow = 0;
    for (const Fading& f : fading) {
        if (f.kind == kBurn) {
            if (length(f.place - eye) >= kFar) continue;
            const std::size_t count = flames_of(f) / 2;
            for (std::size_t i = 0; i < count; ++i) {
                if (flames + made + slow + 2 > kMostFlames || m_random.between(0.0f, 1.0f) > flame_share) continue;
                if (f.body.limbs.empty()) {
                    smoulder(any(f));
                    slow += 2;
                } else {
                    const Limb& limb = f.body.limbs[i];
                    burn(any(limb), m_random.between(0.7f, 1.0f) * limb.radius);
                    made += 2;
                }
            }
        } else if (f.left >= kDustFrom) {
            const float floor = ground(f.place);
            const std::size_t count = flakes_of(f);
            for (std::size_t i = 0; i < count; ++i) {
                if (m_ash.size() >= kMostAsh || m_random.between(0.0f, 1.0f) > dust_share) continue;
                if (f.body.limbs.empty()) {
                    crumble(any(f), m_random.between(0.6f, 1.0f) * 0.1f, floor);  // as large as its flames
                } else {
                    const Limb& limb = f.body.limbs[i % f.body.limbs.size()];
                    crumble(any(limb), m_random.between(0.7f, 1.0f) * limb.radius, floor);
                }
            }
        }
    }
    if (made > 0) m_flames.push_back({made, 15.0f / 60.0f});
    if (slow > 0) m_flames.push_back({slow, 50.0f / 60.0f});
}

void Deaths::clear() {
    m_ash.clear();
    m_flames.clear();
}

// Flames that shrink as they rise, each with its glow.
void Deaths::burn(Vec at, float size) { flame(at, size, 10, 15, -1.0f); }
// Those of an enemy without limbs are small, last longer, and sink.
void Deaths::smoulder(Vec at) { flame(at, m_random.between(0.6f, 1.0f) * 0.1f, 30, 50, 1.0f); }

void Deaths::flame(Vec at, float size, int shortest, int longest, float falls) {
    Flame f;
    f.at = at;
    f.ticks = m_random.whole(shortest, longest);
    f.colour = 0xA0A0FF;
    f.spin = static_cast<int>(m_random.either_way(2.0f, 5.0f));
    f.opacity = 0x7F;
    f.size = size;
    f.size_end = 0.01f;
    f.gravity = falls * 0.0012f * 25.0f / 36.0f;
    f.kind = 1;
    m_particles.add(f);
    f.ticks = m_random.whole(shortest, longest);
    f.colour = kBurnTint;
    f.spin *= -2;
    f.opacity = 0x30;
    f.size *= 6.0f;
    f.size_end = 0.02f;
    f.kind = 0;
    f.picture = {kFlareGlow, 0};
    m_particles.add(f);
}

void Deaths::crumble(Vec at, float size, float floor) {
    Ash a;
    a.at = at;
    a.size = size;
    a.gravity = m_random.between(1.6f, 6.0f) * kPerTick;
    a.floor = floor;
    a.angle = m_random.whole(0, 254);
    a.hang = m_random.whole(100, 120);
    a.puff = m_random.coin();
    // A ball of spikes, smoke, and a splinter of rock. RAC2 shows the first two. Whether it has the last
    // is not known: without one it is smoke too.
    const Picture pictures[3] = {{kFlake, 0, false}, {kSmoke, 0}, {kChips, 10, false}};
    a.picture = pictures[m_random.whole(0, 2)];
    if (next(a)) m_ash.push_back(a);
}

// It hangs where it was and darkens in four steps, falls, lies until 5 seconds after it began to
// fall, and fades.
bool Deaths::next(Ash& a) {
    constexpr int kHangs = 4;
    Fade f;
    f.size = f.size_end = a.size;
    f.angle = a.angle;
    f.nearer = 2;
    f.smoke = true;
    f.picture = a.picture;
    f.colour = 0x232323;
    f.opacity = f.opacity_end = 0x7F;
    while (f.ticks <= 0) {
        f.at = a.at;
        const int part = a.part++;
        if (part < kHangs) {
            f.ticks = a.hang * (part + 1) / kHangs - a.hang * part / kHangs;
            f.colour = mixed(0x232323, 0x373737, 1.0f - (static_cast<float>(part) + 0.5f) / kHangs);
        } else if (part == kHangs) {
            a.lie = kFallTicks;
            const float height = a.at.z - a.floor;
            if (height <= 0.0f) continue;
            // After n ticks it is gravity * n * (n - 1) / 2 lower.
            const float needed = std::ceil((1.0f + std::sqrt(1.0f + 8.0f * height / a.gravity)) * 0.5f);
            const bool lands = needed <= static_cast<float>(kFallTicks);
            f.ticks = lands ? static_cast<int>(needed) : kFallTicks;
            f.gravity = a.gravity;
            a.lie -= f.ticks;
            const auto n = static_cast<float>(f.ticks);
            a.at.z = lands ? a.floor : a.at.z - a.gravity * n * (n - 1.0f) * 0.5f;
            a.puff = a.puff && lands;
        } else if (part == kHangs + 1) {
            if (a.puff) puff(a.at);
            // The game takes a whole step of opacity a tick, so the fade starts a little later.
            f.ticks = a.lie + kFadeTicks - 0x7F;
        } else if (part == kHangs + 2) {
            f.ticks = 0x7F;
            f.opacity_end = 0;
        } else {
            return false;
        }
    }
    m_particles.add(f);
    a.wait = static_cast<float>(f.ticks) / 60.0f;
    return true;
}

void Deaths::puff(Vec at) {
    const float around = m_random.between(0.0f, 6.2831855f);
    Flame f;
    f.at = at + Vec{m_random.either_way(0.0f, 0.15f), m_random.either_way(0.0f, 0.15f), 0.1f};
    f.velocity = {std::cos(around) * 2.0f, std::sin(around) * 2.0f, 0.0f};
    f.ticks = m_random.whole(10, 30);
    f.colour = 0x202020;
    f.spin = m_random.whole(-4, -2);
    f.opacity = 0x7F;
    f.opacity_end = 0;
    f.size = 0.9f;
    f.size_end = 0.4f;
    f.picture = {kSmoke, 0};
    f.smoke = m_random.whole(0, 5) == 0;
    m_particles.add(f);
}

}  // namespace rac3::ry3no
