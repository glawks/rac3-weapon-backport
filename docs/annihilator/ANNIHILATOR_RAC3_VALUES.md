# Annihilator: values read from RAC3's data

Read on 2026-12-25 from the owner's prepared data, in place and read-only. Nothing was changed or copied off the computer.
NTSC-U (SCUS_973.53), level 1's `level.bin`; guns from `lumps/global/006.bin`. Weapon table at 0x2C5640, 0xF0 a row.
Check: class 7271 read the same way gives the Rift Inducer's known scale and sounds.

## 1. Rows 63 to 67
| Field | V1 (63) | V2 (64) | V3 (65) | V4 (66) | V5 Decimator (67) |
|---|---|---|---|---|---|
| Damage (+0x6C) | 25 | 30 | 40 | 55 | 70 |
| Second (+0x70) | 6 | 6 | 6 | 6 | 6 |
| Third (+0x74) | 0 | 0 | 0 | 0 | 0 |
| Fourth (+0x78) | 2.5 | 3 | 4 | 5.5 | 7 |
| Total XP to leave the level (+0x68) | 800 | 2,400 | 6,400 | 12,400 | 0 |
| Max ammo (+0x8A), the same at +0x8E | 20 | 20 | 22 | 22 | 25 |
| Held model (+0x10) | 6244 | 6244 | 6244 | 6244 | 6279 |
| Name (+4) | 2728 | 2729 | 2730 | 2731 | 2732 |

The same in all: price 150,000 (+0x7C, +0x80), a round 20 (+0x84) or 200 (+0x86), crate 2 (+0x88), speed 60 (+0x4C), rate 1.7 (+0x50),
+0x54 to +0x67 all zero, hands 2 (+0x18), firing animation 49, 65 crouching, icon 60081 (+0x38), pickup class 3269 (+0x3A),
+0xA0 0.3 (0x3E99999A), +0xA4 and +0xA8 -0.5, +0xAC 1.0, +0xB4 -1.5708, +0xB8 1.5708. b0 to b3: 1, level, 0x14, 0.

## 2. 0x1DC8E0 to 0x1DC920 (floats, else raw words)
8E0: 0.95, 0x000000F0, 0x00000168, 0.125. 8F0: 0.225, 0.75, 1.5, 0.25. 900: 0.5, 0x46, 0, 0x0E14. 910: 0x0E64, 0.

## 3. Others
- 1DD910: 12.0, 0.4, 0x0000007F, 0x00404040. 920: 0x0A, 0.95, 12.0, 16.0. 930: 0.4, 0.75, 500.0.
- 1DD320: 1, 1, 1, 10 (whole numbers).
- 2B39C0: `01 00 01 00 00 00 05 00 00 00 00 00 00 00 ff 8c`; 2B39D0: `01 00 00 00 00 00 05 00 00 00 00 00 00 00 ff 8c`; zeros from 2B39E0 to 2B3A3F.

## 4. Models (`port/ntsc/level_01/mobys/`)
| Class | Scale (+0x24) | Triangles | Animations, seconds | Box | Pictures |
|---|---|---|---|---|---|
| 6244 gun, V1 to V4 | 0.0612540 | 1047 | 0.367, 0.0, 0.333 | (-3.18, -17.19, -7.03) to (7.77, 2.78, 4.0) | moby_1227 |
| 199904, 199905, 199906 (its parts, +0 to +2) | as 6244 | 252, 52, 128 | none | | moby_1227 |
| 6279 gun, V5; no parts | 0.0508839 | 1526 | 0.367, 0.0, 1.167 | (-3.83, -22.69, -8.47) to (10.42, 4.05, 6.95) | moby_1228 |
| 6292 | 0.0138422 | 140 | none | (-10.65, -9.18, -9.18) to (24, 9.18, 9.18) | moby_0057 |
| 6295 | 0.0552531 | 644 | 0.0 | 16.77 each way | moby_0058 |
| 2690 | 0.0467955 | 120 | 0.0 | (-17.4, -7.96, -7.96) to (24, 7.96, 7.96) | moby_0037 |
| 3790 | 0.0088870 | 148 | none | 24, 23.2, 22.9 each way | moby_0021 |

Neither gun names metal_chrome.

## 5. Point 0 (joint list at the class's +0x1C: a count, then offsets)
- 6244: one entry, at 0x1018: `04 00 01 00 00 01 04 08 08 ff`. 6279: one entry, at 0x1B48: `04 00 01 00 00 01 07 08 08 ff`.
- Read raw, not worked out. By the shape: 4 joints from +5 (01 04 08 08 and 01 07 08 08), ended by ff.
- Joints' places (+0x18, 16 bytes a joint; whole numbers as floats, 1/1024 of a .glb unit): 6244 joint 4 (3617, -9645, 0),
  joint 8 (8687, 0, 0). 6279 joint 7 (4354, -11610, 0), joint 8 (10458, 0, 0). These are at rest, and may be the other way round (inverse).

## 6. Sounds (number: range, volume of 1024, pitch in 128ths of a semitone)
- 6244: 0: 35, 1740, 0. 1: 35, 1433, 381. 2: 35, 1024, 0.
- 6279: 0: 35, 1740, 0. 1: 35, 1433, 0. (No third.)
- 6292: 0: 64, 1740, 0. 1: 64, 1740, 0. 6295: 0: 40, 1433, 0. 1: 48, 1945, 0. 2690: 0: 64, 1740, 0.
- 3790: 0: 40, 1740, 0. 1: 45, 1536, -127.

## 7. Texts
Vendor texts by row (+0x3E): 2767, 5465 to 5468. Ammo pickup (+0x34): 2812, V5 3480. Level reached: 3195 to 3198.
Names read as Annihilator, Annihilator V2 to V4, Decimator. In short, V1's vendor text promises guided mini-missiles; V2's mines scattered at
the hit; V3's mines that roll and home; V4's better tracking and a lock; V5's a dozen missiles that each track by themselves.
V1's (2767) is short enough for the framework. The later ones hold colour codes (0x08, 0x0C) and line breaks (0x01).

## 8. Gun glow, item 63 (`func_L01_004DF888`)
The gun's colour goes between 0x2F2F2F and 0xAFAFAF by sin(phase) * 0.5 + 0.5, the phase 0.040724352 more each tick, from 23 ticks after he
draws it. The same at every level, with no sprite. It is the RY3NO's (item 151) to the number.

## 9. The end of the barrel, worked out from section 5
Taken as each joint's place from the one before it, joint 4 or 7 and then joint 8 along the barrel (-y) give the same point on both guns once
scaled: (0.2164, -1.0966, 0). 6244: 3617 x 0.0612540 / 1024 and (9645 + 8687) x 0.0612540 / 1024. 6279: 4354 x 0.0508839 / 1024 and
(11610 + 10458) x 0.0508839 / 1024. It lies at the front of the gun's box (y -1.05 and -1.15). **An inference, not a read value.**

## 10. How the raw words are used
- 1DC8E0: a mine keeps 0.95 of its speed into a surface, lives 240 to 360 ticks, is 0.125 in radius and has a shadow of 0.225.
  1DC8FC: 0.25 and 0.5 for V4's heavy ones. 1DC904: armed after 70 ticks. The scales 0.75 and 1.5 are the Bouncer's; the Annihilator's mines
  have 0.275 and 0.55 in the code.
- 1DD910: the embers at the muzzle. Cone 12 degrees, scatter 0.4, opacity 0x7F, colour 0x404040, 10 ticks, drag 0.95, speed 12 to 16, size
  0.4 to 0.75, growth 500.
- 2B39C0: rumble. Each row is a square wave of no length at 0x8C (140 of 255) for a count of 5, for one motor each.
- The fourth column of damage is a tenth of the first: what a mine does in the code.
