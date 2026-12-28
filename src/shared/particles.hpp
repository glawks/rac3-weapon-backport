// SPDX-License-Identifier: GPL-3.0-or-later
// The particles RAC3's weapons make. RAC2 has the same routines, so an effect is given in the
// numbers RAC3's code passes, and the game answers through Particles (game_particles.hpp). Tests can
// stand in for it.
//
// Ticks are of 60 a second and speeds in units a second. Colours are the games' own: 0xBBGGRR,
// with 0x80 for full, as for opacity.
#pragma once

#include <cstdint>

#include "shared/vec.hpp"

namespace rac3 {

// One of the pictures the game has for a kind of particle: entry `entry` of kind `kind`'s list.
struct Picture {
    int kind = -1;  // -1: the one its routine picks
    int entry = 0;
    bool known = true;  // RAC2's own code uses it. Else it is looked for first, with plain smoke instead
};

// A spark or puff that fades out: RAC3's func_L01_0046A610 (type 0x2C).
struct Ember {
    Vec at, velocity;
    int ticks = 0;
    int opacity = 0x80;
    std::uint32_t colour = 0;
    int spin = 0;
    float size = 0.0f;         // units
    float growth = 0.0f;       // 210000ths of a unit a tick
    float drag = 1.0f;         // the part of its speed it keeps each tick
    float w = 1.0f;            // passed on as it is
    Picture picture;
    bool smoke = false;        // covers what is behind it instead of adding light
};

// A picture that grows and fades where it is, or as it falls: func_L01_0046FB40 (type 0x55).
struct Fade {
    Vec at;
    int ticks = 0;
    std::uint32_t colour = 0;
    int opacity = 0x80, opacity_end = 0;
    float size = 0.0f, size_end = 0.0f;
    float gravity = 0.0f;      // units a tick a tick
    int angle = -1;            // 0 to 255, -1 for any
    int nearer = -1;           // drawn this much nearer to the eye, -1 for its routine's own
    bool smoke = false;
    Picture picture;
};

// A flame that flies off and falls: func_L01_004713C8 (type 0x61).
struct Flame {
    Vec at, velocity;
    int ticks = 0;
    std::uint32_t colour = 0;
    int spin = 0;
    int opacity = 0x80;
    int opacity_end = -1;      // -1: the same to its end
    float size = 0.0f, size_end = 0.0f;
    float gravity = 0.0f;      // units a tick a tick
    int kind = 0;
    bool smoke = false;
    Picture picture;
};

// A flash that swells quickly and fades: func_L01_00470C78 (type 0x5C).
struct Flare {
    enum class Angle { First, Second, Any };
    Vec at;
    int ticks = 0;
    std::uint32_t colour = 0;
    int opacity = 0x80;
    Angle angle = Angle::Any;
    int spin = 0;
    float size = 0.0f, size_end = 0.0f;
    Picture picture;
};

// A flash that flies off as it swells and fades, in its routine's own picture: func_L01_0046B458.
struct Glint {
    Vec at, velocity;
    int ticks = 0;
    std::uint32_t colour = 0;
    int opacity = 0x80;
    int spin = 0;
    float size = 0.0f, size_end = 0.0f;
    bool any_angle = false;    // starts turned at random, and stays with what the hero stands on
};

// A line of light from `tail` to `head` that flies on: func_L01_004660F8 (type 0x13).
struct Streak {
    Vec tail, head, velocity;
    std::uint32_t colour = 0x307F7F7F, colour_end = 0x307F7F7F;  // with the opacity on top
};

// A spark that flies off and falls while its colour changes: func_L01_00462190 (type 0x0F).
struct Spark {
    Vec at, velocity;
    int ticks = 0;
    std::uint32_t colour = 0, colour_end = 0;  // with the opacity on top
    float size = 0.0f;
    float gravity = 0.0f;      // units a tick a tick
    Picture picture;
    bool trail = false;        // it leaves smaller ones behind, one every other tick
};

// A shell that grows around a blast: func_L01_002F9578 (moby class 0x70).
struct Dome {
    Vec at;
    Vec lift;                  // units a second
    int ticks = 0;
    int red = 0, green = 0, blue = 0, opacity = 0;  // 0 to 255
    float scale = 1.0f;
};

// A turning puff of smoke or light that swells and drifts: func_L01_00463B28 (type 0x17).
struct Puff {
    enum class Life { Fades = 2, ComesAndFades = 3 };  // the routine's own numbers
    Vec at, velocity;
    int ticks = 0;
    std::uint32_t colour = 0;  // with the opacity on top
    int opacity = 0x7F;        // the most it has on its way
    Life life = Life::Fades;
    int come_ticks = 0;        // for ComesAndFades
    int spin = 0;
    float jitter = 0.0f;       // units: `at` is this much off, at random
    float growth_min = 1.0f, growth_max = 1.0f;  // its size is multiplied by this each tick
    float size = 0.0f;         // units
    int angle = -1;            // 0 to 255, -1 for any
    int nearer = -1;           // drawn this much nearer to the eye, -1 for its routine's own
    bool smoke = false;        // covers what is behind it instead of adding light
};

// A glowing splinter that flies off and falls: func_L01_00469F38 (type 0x5A).
struct Glare {
    Vec at, velocity;
    int ticks = 0;
    float gravity = 0.0f;      // units a tick a tick
};

// A puff that rises from behind a small missile: func_L01_00473268 (type 0x6E).
struct Rising {
    Vec at;
    int ticks_min = 0, ticks_max = 0;
    float size = 0.0f;         // units
    bool smoke = false;        // covers what is behind it instead of adding light
};

// A piece of wreckage that flies off, turning, and falls.
struct Debris {
    Vec at, velocity;
    int ticks = 0;
};

class Particles {
public:
    virtual ~Particles() = default;
    virtual void add(const Ember&) = 0;
    virtual void add(const Fade&) = 0;
    virtual void add(const Flame&) = 0;
    virtual void add(const Flare&) = 0;
    virtual void add(const Streak&) = 0;
    virtual void add(const Spark&) {}
    virtual void add(const Dome&) = 0;
    virtual void add(const Glint&) {}
    virtual void add(const Puff&) {}
    virtual void add(const Glare&) {}
    virtual void add(const Rising&) {}
    virtual void add(const Debris&) {}
};

}  // namespace rac3
