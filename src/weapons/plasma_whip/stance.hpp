// SPDX-License-Identifier: GPL-3.0-or-later
// What the hero is doing, by the names and numbers of rac2-decomp's hero_state.h and hero.h. RAC3 has the same states
// and the same numbers for them. No engine calls here.
#pragma once

#include <cstdint>

namespace rac3::plasma_whip {

enum State : std::int32_t {
    kIdle = 0x00, kLook = 0x01,
    kFall = 0x06, kJump = 0x07, kPackGlide = 0x08, kRunJump = 0x09,
    kHighJump = 0x0B, kDoubleJump = 0x0E, kWallJump = 0x11,
    kCombo = 0x13,       // the wrench's three swings on the ground
    kSlam = 0x14,        // its blow out of a jump
    kLookWithWeapon = 0x1D,
    kSwingFall = 0x2C, kJump137 = 0x89,
};
enum Mode : std::int32_t { kModeIdle = 0, kModeRun = 1, kModeJump = 4, kModeAttack = 6, kModeCrouch = 12 };

struct Stance {
    std::int32_t state = kIdle, mode = kModeIdle;
    std::int32_t timer = 0;        // ticks in this state
    int swing = 0;                 // which of the three, while swinging
    float frame = 0.0f;            // of his animation
    bool changing = false;         // the last animation still blends into this one
    bool landed = false;           // just now, in a jump's state
    bool falling = false;          // past the top of his jump
    float above_ground = 0.0f;
    int high_jump_way = 0;
    bool rail_near = false;        // one to grab
    bool slipping = false;         // on ground too steep to stand on
    bool looking = false;          // in first person
    bool locked = false;           // the game does not let him use what he holds
    bool hands_full = false;       // that, or he is still drawing it
    bool looks_through = false;    // an item_mode of the game's: its melee states would throw the wrench
    bool throw_button = false;     // R1
};

}  // namespace rac3::plasma_whip
