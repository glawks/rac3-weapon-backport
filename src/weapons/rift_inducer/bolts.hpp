// SPDX-License-Identifier: GPL-3.0-or-later
// The Rift Ripper's bolts: how rift_update strikes at V5 (func_L01_003749E8, NTSC-U func_L01_00373990)
// and RAC3's lightning (shared/lightning.hpp).
// No engine calls here, so tests can run it.
#pragma once

#include <cstdint>
#include <vector>

#include "shared/lightning.hpp"
#include "shared/particles.hpp"
#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"
#include "weapons/rift_inducer/rifts.hpp"

namespace rac3::rift_inducer {

constexpr std::uint32_t kBoltColour = 0x800530;  // purple, 0xBBGGRR
constexpr float kBoltShare = 0.1f;               // of the weapon's damage

// The game's side of it.
class Struck {
public:
    virtual ~Struck() = default;
    // Who can be struck within `reach` of `centre`.
    virtual std::vector<Target> strikeable(Vec centre, float reach) = 0;
    // Where a bolt ends on `target`. False once it is gone.
    virtual bool aim(Target target, Vec& at) = 0;
    virtual void strike(Target target, Vec from, Vec way, float damage) = 0;
    virtual void spark(const Glint& glint) = 0;
};

struct Bolt : Lightning {
    Target target;
    std::uint32_t rift = 0;  // the id of the hole it comes from
};

class Bolts {
public:
    explicit Bolts(const Pace& pace, std::uint32_t seed = 1) : m_pace(pace), m_random(seed) {}

    // One game tick, after the holes'. Holes strike while `ripper` is true. `damage` is the weapon's now.
    void tick(const std::vector<Rift>& rifts, bool ripper, float damage, const BoltShape& shape, Struck& game);

    const std::vector<Bolt>& all() const { return m_all; }
    void clear() { m_all.clear(); }

private:
    Pace m_pace;
    Random m_random;
    std::vector<Bolt> m_all;
};

}  // namespace rac3::rift_inducer
