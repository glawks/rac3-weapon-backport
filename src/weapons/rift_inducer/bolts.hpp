// SPDX-License-Identifier: GPL-3.0-or-later
// The Rift Ripper's bolts: how rift_update strikes at V5 (func_L01_003749E8, NTSC-U func_L01_00373990)
// and RAC3's lightning, moby class 0x1195 (func_L01_0034E558, func_L01_0034E808 and
// func_L01_0034EAA0, NTSC-U func_L01_0034DAA0 and func_L01_0034DFD0).
// No engine calls here, so tests can run it.
#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "shared/particles.hpp"
#include "shared/random.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"
#include "weapons/rift_inducer/rifts.hpp"

namespace rac3::rift_inducer {

constexpr std::uint32_t kBoltColour = 0x800530;  // purple, 0xBBGGRR
constexpr float kBoltShare = 0.1f;               // of the weapon's damage

// The numbers of RAC3's lightning.
struct BoltShape {
    int life = 0;  // ticks
    float noise_min = 0.0f, noise_max = 0.0f;
    float bow = 0.0f, bow_turn = 0.0f;                    // the first line; the turn in degrees a tick
    float wave = 0.0f, wave_side = 0.0f, wave_back = 0.0f, wave_step = 0.0f;  // the second
    float swell_turn = 0.0f, swell_step = 0.0f;           // how the second line's height changes
};
// NTSC-U 0x1DD450 to 0x1DD474 and 0x1DD48C. PAL's are not read: only its life is known to be shorter, as
// func_L01_0034E558 works it out.
constexpr BoltShape bolt_shape(bool pal) {
    return {pal ? 12 : 15, 0.0f, 0.2f, 0.1f, 10.0f, 0.75f, 0.5f, 0.802851439f, 0.994837642f, 0.0523599982f, 0.209439993f};
}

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

struct Bolt {
    Target target;
    std::uint32_t rift = 0;  // the id of the hole it comes from
    Vec from, to;
    int life = 0, wait = 0;  // ticks: until it is over, and until it hits
    float bow = 0.0f, wave = 0.0f, swell = 0.0f;  // angles
    // Its two lines, x along the way from `from` to `to`. RAC3 never sets the second one's last point.
    std::array<Vec, 10> first{};
    std::array<Vec, 20> second{};
};

class Bolts {
public:
    explicit Bolts(const Pace& pace, std::uint32_t seed = 1) : m_pace(pace), m_random(seed) {}

    // One game tick, after the holes'. Holes strike while `ripper` is true. `damage` is the weapon's now.
    void tick(const std::vector<Rift>& rifts, bool ripper, float damage, const BoltShape& shape, Struck& game);

    const std::vector<Bolt>& all() const { return m_all; }
    void clear() { m_all.clear(); }

private:
    void reach_out(Bolt& b, const BoltShape& shape);
    void burst(const Bolt& b, Struck& game);

    Pace m_pace;
    Random m_random;
    std::vector<Bolt> m_all;
};

}  // namespace rac3::rift_inducer
