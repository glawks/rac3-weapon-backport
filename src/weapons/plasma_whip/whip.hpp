// SPDX-License-Identifier: GPL-3.0-or-later
// The whip at work: the rope in his hand or thrown, whom it strikes, and the waves it sends out. whip_rope_hit,
// whip_line_hit and the second half of plasma_whip_update (NTSC-U func_L01_00357F10 and func_L01_00356110 in
// rac3-decomp). No engine calls here, so tests can run it.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "shared/repeat_hits.hpp"
#include "shared/vec.hpp"
#include "shared/world.hpp"
#include "weapons/plasma_whip/balance.hpp"
#include "weapons/plasma_whip/flight.hpp"
#include "weapons/plasma_whip/pace.hpp"
#include "weapons/plasma_whip/rope.hpp"
#include "weapons/plasma_whip/stance.hpp"
#include "weapons/plasma_whip/waves.hpp"

namespace rac3::plasma_whip {

// The game's side of it.
class Field : public Flight::Level {
public:
    // The first thing between two points, the level or somebody.
    virtual bool shot(Vec from, Vec to, Contact& contact) = 0;
    virtual bool ground(Vec from, Vec to, Vec& at) = 0;
    virtual std::vector<Body> bodies() = 0;
    virtual std::uint32_t identity(int slot) = 0;
    virtual void hurt(const Body& victim, float damage, Vec from, Vec push, std::uint32_t kind) = 0;
};

// A piece of the whip that touched something.
struct Touch {
    Vec from, to;        // the piece
    Vec at, normal;      // the place, and the way out of it
    bool enemy = false;
};

class Whip {
public:
    struct Now {
        bool held = false;
        std::size_t level = 0;  // from 0
        Grip hand;              // the handle in his hand
        Vec chest;              // from where a cutting wave leaves
        Vec forward;            // the way his body faces
        Stance stance;
    };

    explicit Whip(bool pal)
        : m_pace{pal}, m_rope(m_pace), m_flight(m_pace), m_shocks(m_pace), m_cuts(m_pace), m_hits(m_pace.ticks(10)),
          m_shock_hits(m_pace.ticks(10)), m_cut_hits(m_pace.ticks(10)) {}

    // One game tick.
    void step(const Now& now, const Balance& balance, Field& field);
    void toss(Vec way) { m_toss = true, m_toss_way = way; }
    // A swing he does not make himself, where the game could not be told to have him do it.
    void swing_alone() { m_alone = 1; }
    void clear();

    bool thrown() const { return m_toss || m_flight.away(); }
    const Grip& handle() const { return m_flight.grip(); }
    Vec handle_at(const Grip& hand) const { return m_flight.away() ? m_flight.grip().at : hand.at; }
    const Rope& rope() const { return m_rope; }
    const CuttingWaves& cuts() const { return m_cuts; }
    // Of this tick.
    const std::vector<Touch>& touches() const { return m_touches; }
    const std::vector<Eruption>& eruptions() const { return m_eruptions; }

private:
    static constexpr std::uint32_t kEarlyHit = 0x110000, kLateHit = 0x210000;  // V1 and V2's kind of hit, and all others

    void strike(const Now& now, float damage, Field& field);
    void waves(const Now& now, float damage, Field& field);

    Pace m_pace;
    Rope m_rope;
    Flight m_flight;
    ShockWaves m_shocks;
    CuttingWaves m_cuts;
    RepeatHits m_hits, m_shock_hits, m_cut_hits;
    std::vector<Touch> m_touches;
    std::vector<Eruption> m_eruptions;
    bool m_toss = false;
    Vec m_toss_way;
    int m_alone = 0;                          // ticks of such a swing, from 1
    std::int32_t m_last_state = 0, m_last_timer = 0;
    bool m_sent = false;                      // this strike's wave
    std::size_t m_level = 0;
};

}  // namespace rac3::plasma_whip
