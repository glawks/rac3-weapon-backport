# Disc Blade Gun: values read from RAC3's data

Read on 2026-12-25 from the owner's prepared data, in place and read-only. Nothing was changed or copied off the computer.
NTSC-U (SCUS_973.53), level 1's `level.bin`; the guns from `lumps/global/006.bin`. PAL was not read.
**Check:** class 7271, read the same way, gives the Rift Inducer's known scale and sounds.

## 1. Weapon table, rows 79 to 83 (table at 0x2C5640, 0xF0 a row)
| Field | V1 (79) | V2 (80) | V3 (81) | V4 (82) | V5 Multi-Disc Gun (83) |
|---|---|---|---|---|---|
| Damage (+0x6C) | 25 | 30 | 35 | 40 | 45 |
| Total XP to leave the level (+0x68) | 700 | 2,100 | 6,100 | 12,100 | 0 |
| Price (+0x7C and +0x80) | 175,000 | 140,000 | 140,000 | 140,000 | 140,000 |
| Held model (+0x10) | 6246 | 6246 | 6246 | 6246 | 7236 |

The same in all: max and starting ammo 25 (+0x8A, +0x8E), crate 2 (+0x88), a round 10 (+0x84), icon 60082 (+0x38).

The published "power" of 500, 600, 1,400, 2,400 and 3,600 would have been 25, 30, 70, 120 and 180. The first two agree with the disc,
the others do not. The disc's are used.

## 2. Tuning values (NTSC-U addresses)
| Address | Name in rac3-decomp | Value |
|---|---|---|
| 1DD980 | `disc_blade_muzzle_offset` | (0.35, -1.1, 0) |
| 1DD990, 1DD9A0 | `disc_blade_barrel_offset_a`, `_b` | (0.4, -1.2, -0.2), (0.4, -1.2, 0.2) |
| 1DD9E8 | `disc_blade_sprite_texture` | 57 |
| 1DD9FC | `disc_blade_sprite_roll_degrees` | 1 |
| 1DDA00, 1DDA04 | `disc_blade_sprite_core_size`, `_glow_size` | 0.11, 0.5 |
| 1D63D4, 1D63D8 | `trail_ribbon_alpha_blend_b`, `_d` | 2, 1: light added on top |
| 1D63E0 | `trail_ribbon_uv_u`, `_v` | u 0.5 at all four corners, v 0, 1, 0, 1 |
| 1DB030 | D_L01_001DAFF0, the switch for another cone | 0: off |

## 3. Models (`port/ntsc/level_01/mobys/`)
| Class | What | Scale (+0x24) | Triangles | Movements, seconds |
|---|---|---|---|---|
| 6246 | gun, V1 to V4 | 0.0416605 | 712 | 0.367, 1.333, 0.333 |
| 199936, 199937, 199938 | its parts for V2, V3, V4 | as 6246 | 146, 68, 336 | none |
| 7236 | gun, V5, without parts | 0.0451082 | 1338 | 0.367, 1.333, 0.333 |
| 6247 | disc | 0.0258714, set anew by its update | 340 | 0 |

Both guns have triangles that glow. Item 79's glow in `func_L01_004DF888` is the same at every level: from 0x2F2F2F to 0xAFAFAF and back,
0.040724352 radians a tick, without a sprite.

## 4. Sounds (volume of 1024, pitch in 128ths of a semitone)
| Class | Sound | Range | Volume | Pitch |
|---|---|---|---|---|
| 6246 | 0, 1 (shot), 2 (empty), 3 | 35, 64, 35, 35 | 1536, 1740, 1228, 921 | 0, 0, 381, 0 |
| 7236 | 0, 1 (shot), 2 (empty) | 35, 64, 35 | 1228, 1740, 1228 | 0, 0, 381 |
| 6247 | 0 (hum), 1 (bounce), 2, 3 (hit), 4 (blast) | 50, 70, 80, 80, 70 | 921, 1740, 1638, 1638, 1638 | 0 |

## 5. Texts
Names 186 and 2700 to 2703, vendor 2769 and 5479 to 5482, ammo 2810 (V5: 4632), level reached 4618 to 4621.

V2's and V3's vendor texts agree with the code: a new target after each bounce, and from V3 on after each enemy too. V4's says that it flies
further and homes better. The code gives V4 a longer reach when it looks for a target (35 units, not 20), and the same homing. The mod follows
the code.
