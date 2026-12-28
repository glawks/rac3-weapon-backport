# Rift Inducer: values read from RAC3's data

Read on 2026-12-23 from the owner's prepared data, in place and read-only. Nothing was changed or copied off the computer.

- **Disc:** NTSC-U, SCUS_973.53 (`iso_data/rac3/buildinfo.json`, `elf_sha1` 601012bb03ef1213ad1253baebae8a071b8a7df7). PAL was not read.
- **Folder:** OpenRAC's `rac3/data`.
- **Source file**, unless another is named: `iso_data/rac3/lumps/levels/01/level.bin`. Addresses are level 1's.
- Field names are from `include/structs/weapon.h` in rac3-decomp 47fb8494.

## 1. Weapon table, rows 95 to 99 (table at 0x2C5640)

| Field | V1 (95) | V2 (96) | V3 (97) | V4 (98) | V5 Rift Ripper (99) |
|---|---|---|---|---|---|
| Damage (+0x6C) | 50 | 65 | 75 | 85 | 100 |
| Second damage (+0x70) | 5 | 5 | 5 | 5 | 5 |
| Third (+0x74) | 0 | 0 | 0 | 0 | 0 |
| Fourth (+0x78) | 5 | 6.5 | 7.5 | 8.5 | 10 |
| Total XP to leave the level (+0x68) | 800 | 2,400 | 6,400 | 12,400 | 0 |
| Price (+0x7C, and the same at +0x80) | 180,000 | 250,000 | 250,000 | 250,000 | 250,000 |
| Max ammo (+0x8A) | 8 | 8 | 10 | 10 | 12 |
| Starting ammo (+0x8E) | 8 | 8 | 10 | 10 | 12 |
| Held model (+0x10) | 7271 | 7271 | 7271 | 7271 | 6250 |
| Next row (+0x46) | 96 | 97 | 98 | 99 | 100 |

The same in all five: crate ammo 1 (+0x88), one round 100 bolts (+0x84) or 1,000 at vendor kind 4 (+0x86), shots a
second 1.7 (+0x50), shot speed 60 (+0x4C), both hands (+0x18 = 2), firing animation 49, 65 crouching (+0x24, +0x2C),
icon 60078 (+0x38), ammo pickup class 3269 (+0x3A).

**Checks:** max ammo reads 8, 8, 10, 10, 12 as expected. Row 151 read the same way gives the RY3NO's known values. The
five rows are byte for byte the same in all 33 other story-side levels read (2 to 14, 16 to 24, 26 to 36). They are not in the
multiplayer programs (39 to 55) in this form.

**To note:**
- The held models are as follows (the analysis first had them the other way round): **7271 (0x1C67) is V1 to V4, 6250 (0x186A) is V5.**
- The gun's NTSC-U code waits a fixed 30 ticks between shots and draws a speed of 60 to 80. It does not read the
  table's 1.7 or 60 in `func_L01_00372990`.
- XP is in points, as in the RY3NO's table (RAC3 stores 1/32 points).

## 2. Tuning values

NTSC-U is PAL + 0x40, from the paired functions and `config/us/levels/names.tsv`. These are the starting values in the
program. The game changes the six angles while it runs.

| PAL | NTSC-U | Value | Used by (PAL) |
|---|---|---|---|
| 1DDA10 | 1DDA50 | (0, -1, 0, 1) | muzzle place, V5 |
| 1DDA20 | 1DDA60 | (0, -0.7, 0, 1) | muzzle place, V1 to V4 |
| 1DDA44 | 1DDA84 | 1 (whole number) | `func_L01_00373F78`: takes the larger muzzle sparkles, 0.4 and 0.3 |
| 1DDA70 | 1DDAB0 | (0.866, 0, -0, 1) | trail `func_L01_003773C0`, point 1 |
| 1DDA80 | 1DDAC0 | (-0.433, 0.75, -0, 1) | trail, point 2 |
| 1DDA90 | 1DDAD0 | (-0.433, -0.75, -0, 1) | trail, point 3 |
| 1DDAA0 | 1DDAE0 | 0.4 | trail: distance of the points |
| 1DDAA4 | 1DDAE4 | 0.1 | trail: speed of the puffs |
| 1DDAB0, B4, B8 | 1DDAF0, F4, F8 | 500, 500, 500 | trail: turn in degrees a second, each axis |
| 1DDAD4 | 1DDB14 | 1.0 | flight `func_L01_003770A8`: first disc's turn, degrees a frame |
| 1DDAE0 | 1DDB20 | 0 | flight: angle |
| 1DDAE4 | 1DDB24 | 1.5707964 | flight: angle |
| 1DDAE8 | 1DDB28 | 3.1415927 | flight: angle |
| 1DDAEC, F0, F4 | 1DDB2C, 30, 34 | 0, 0, 0 | flight: angles |
| 1DDAF8 | 1DDB38 | 0.4 | flight: drawn size |

Between them, with no use found for this weapon (raw words): 1DDAA8 and AC are 0; 1DDABC -180.0; 1DDAC0 0.05;
1DDAC4 0x00FF4020; 1DDAC8 20; 1DDACC 32; 1DDAD0 0x207F7F7F; 1DDAD8 0.11; 1DDADC 0.5.

## 3. Rumble pattern (PAL 2B3A40, NTSC-U 2B3AC0)

```
05 00 00 00  00 00 08 00  00 00 04 00  04 00 b4 78
```

then seven rows of zeros, up to 0x2B3B40. In `rumble_start`'s fields: b0 5, b1 to b3 0, s4 0, s6 8, s8 0, s10 4, s12 4,
e 180, f 120. No row starts with 255, so the code counts 8 steps and starts only when all eight slots are free.

## 4. Models

All three are exported in `port/ntsc/level_01/mobys/`. Scales are from the class headers (+0x24): the guns' in
`lumps/global/006.bin`, the shot's in level 1. The same reading gives the known scales of 6257 and 7649.

| Class | What | Scale | Triangles | Animations | Pictures |
|---|---|---|---|---|---|
| 7271 | gun, V1 to V4 | 0.0420954 | 1332 | 3 | moby_1237, metal_chrome |
| 216336, 216337, 216338 | parts of 7271 | that of 7271 | 168, 120, 176 | none | moby_1237 |
| 6250 | gun, V5 | 0.0497331 | 2048 | 3 | moby_1230, metal_chrome |
| 6251 | shot and black hole | 0.0019835 | 24 | none | moby_0053 |

- 6250 and 6251 have no part files (200000 to 200003 and 200016 to 200019 are absent).
- `func_L01_00372990` sets the mask to 1, 3 and 7 at V2, V3 and V4. **Worked out, not seen:** by the RY3NO's bit order
  that is 216336 at V2, plus 216337 at V3, plus 216338 at V4.

## 5. Sounds

Numbers are the class's own. Volume is of 1024, pitch in 128ths of a semitone. The minimum volume is 0 in all.

| Class | Sound | Range | Volume | Pitch |
|---|---|---|---|---|
| 7271 (bank of 6) | 0 | 35 | 1024 | 0 |
| | 1 | 35 | 1843 | 0 |
| | 2, 3, 4 | 64 | 20 | 0 |
| | 5 | 25 | 1638 | 381 |
| 6250 (bank of 7) | 0 | 25 | 1331 | 0 |
| | 1 | 35 | 1843 | 0 |
| | 2, 3, 4 | 64 | 2048 | 0 |
| | 5 | 35 | 1638 | 381 |
| | 6 | 35 | 1024 | 0 |
| 6251 (level 1's bank, sounds 188, 189, 190) | 0 | 40 | 1331 | 0 |
| | 1 | 45 | 1740 | 0 |
| | 2 | 50 | 1126 | 0 |

The gun banks are in `lumps/global/006.bin`, found through `toc.bin`. The sounds were not played.

## 6. Icon and texts

Icon 60078 is in level 1's HUD data, with one entry found. It was not decoded or looked at.

| Text | Id | English |
|---|---|---|
| Names, V1 to V5 | 193, 2684, 2685, 2686, 2687 | Rift Inducer; Rift Inducer V2; V3; V4; Rift Ripper |
| Vendor, V1 | 2770 | The Rift Inducer creates small black holes that suck enemies into another dimension. |
| Vendor, V2 | 5486 | Black holes created by V2 will automatically combine together when they are in close proximity. The new, larger black hole generates stronger suction and can be used to destroy larger enemies. |
| Vendor, V3 | 5487 | V3 can lock on to enemies.Combine multiple black holes to suck in larger enemies. / See the moves menu for how to lock on to enemies. |
| Vendor, V4 | 5488 | V4 generates rifts with enhanced suction, allowing them to swallow enemies from further away. Combine multiple black holes to suck in larger enemies. / Lock on mod enabled. |
| Vendor, V5 | 5489 | The Rift Ripper electrocutes enemies with each shot.  Enemies standing near the target are also struck with crackling arcs of electricity. / Lock on mod enabled. |
| Level reached, V2 to V5 | 2655 to 2658 | You upgraded to the Rift Inducer V2 ! (V3, V4 alike); You got the Rift Ripper ! |
| Ammo, V1 to V4 and V5 | 2667, 4583 | Got %d Rift Inducer ammo; Got %d Rift Ripper ammo |

The code has no combining and one size at every level: see section 4 of the [analysis](RIFT_INDUCER_BACKPORT_ANALYSIS.md).

## 7. Not read

- PAL's values.
- What the icon looks like and how the sounds sound.
- Which part file shows at which level, as seen in the game.
