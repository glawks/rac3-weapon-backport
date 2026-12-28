# RY3NO Stage 0 results

What the owner's prepared NTSC-U data (SCUS_973.53, OpenRAC 1.2.1-dev build 9258f9a7d) says, read on 2026-12-22.
No RAC3 file is in this repository. The in-game checks were run by the owner in RAC2 the same day, with the
[probe](../../probe/README.md) 0.1.0 as the only mod (section 5).

## 1. Authentic values

Weapon table rows 151 to 155, `struct WeaponRow` (0xF0 bytes, table at 0x2C5640 in level 1's program). Level 20's
program holds the same five rows byte for byte. Other levels and PAL were not compared.

| Field | V1 | V2 | V3 | V4 | V5 RYNOCIRATOR |
|---|---|---|---|---|---|
| Row | 151 | 152 | 153 | 154 | 155 |
| Damage (+0x6C) | 300 | 350 | 400 | 450 | 500 |
| Second damage (+0x70) | 30 | 35 | 40 | 45 | 50 |
| Shots per second (+0x50) | 1.0 | 1.0 | 1.0 | 1.0 | 1.0 |
| Shot speed, units a second (+0x4C) | 50 | 50 | 50 | 50 | 50 |
| Total XP to leave the level (+0x68) | 20,000 | 50,000 | 90,000 | 140,000 | none, last level |
| Max ammo (+0x8A), also given at first (+0x8E) | 25 | 30 | 35 | 40 | 50 |
| Held model (+0x10) | 6257 | 6257 | 6257 | 6257 | 7649 |

The same for all five: price 3,000,000 bolts (+0x7C), one round 1,000 (+0x84) or 10,000 at vendor kind 4 (+0x86),
**0 rounds from ammo crates** (+0x88), held in both hands (+0x18 = 2), firing animation 49 (65 crouching), icon 60012,
ammo pickup class 3269.

**How the code uses them** (from the analysis; the results are worked out, not measured):

| | V1 | V2 | V3 | V4 | V5 |
|---|---|---|---|---|---|
| Missiles in a shot | 8 | 16 | 16 | 16 | 16 |
| Time between shots (`1 / rate`, times 1.3 from V2) | 1.0 s | 1.3 s | 1.3 s | 1.3 s | 1.3 s |
| Damage of one missile | 300 direct, 30 splash | 350 area | 400 area | 450 area | see the strike below |
| Missile speed | 50 | 40 | 40 | 40 | 40 |

- From V2 the missile code uses only +0x6C. The second damage is not read there.
- V5's strike deals +0x6C, 500, to each of up to 32 enemies.
- The XP steps are in points. RAC3 stores experience in 1/32 points and compares `item_xp >> 5` with the table
  (`xp_level_check`), and RAC2 does the same. The framework compares stored units, so it needs the table's value times 32.
- That the time is in seconds follows from the field's name. The countdown helper's source is still missing.

**For RAC2 mode:** these numbers suit RAC3's enemies. RAC2 enemies have different health, so nothing here is a RAC2
value yet.

## 2. Models

OpenRAC exports all of them as `.glb`, in `port/ntsc/level_01/mobys/`.

| Model | Class | Scale | Triangles |
|---|---|---|---|
| Gun, V1 to V4 | 6257 | 0.0494892 | 1456, 3 animations |
| Parts added by level | 200112, 200113, 200114 | 0.0494892 | 216, 240, 212 |
| RYNOCIRATOR | 7649 | 0.0570947 | 2035, 3 animations |
| V1 missile (0x1873) | 6259 | 0.0773091 | small |
| V2 and later missile (0x1DCE) | 7630 | 0.0019835 | small |
| V5 strike (0x1DF6) | 7670 | - | no mesh: drawn by code |

- **The part mask is confirmed.** `ryno_update` sets `m+0x7C` to 4, 6 and 7 at V2, V3 and V4. The three parts are its
  bits 0, 1 and 2, so V2 shows part 200114, V3 adds 200113 and V4 adds 200112.
- So F4 (a model per level) **is** needed for the RAC3 look at V2 to V5, or the backport must draw its own hand model.
- The gun models were decoded from the disc's item banks with OpenRAC's extractor and drawn to a picture. They are
  complete, and they show in RAC2 (section 5).
- The V2 missile's class scale makes it about 0.1 units long. The spawn code may enlarge it: to be checked.

## 3. Icon

**The original icon can be read.** This corrects the earlier finding that its layout was unknown.

RAC1's HUD layout, as OpenRAC documents it in `port/assets/world/hud.h`, also reads RAC3's level 1 HUD data. Icon id
60012 gives one frame of 32 by 32 pixels in 256 colours: the mushroom cloud. OpenRAC does not export it, so the mod
would decode it from `iso_data/rac3/lumps/levels/01/level.bin`, which is compressed. It is a grey picture that the
game tints. Our own icon stays the fallback.

## 4. RAC2 collision on each disc

| Disc | `CollLine` | Status |
|---|---|---|
| NTSC-U v1.01 | `func_002761F8` | used by blaster-example |
| PAL | `func_00276098` | named in OpenRAC's `release_names.json`, not run |
| NTSC-U v2.00 | `func_00276208` | named in OpenRAC's `release_names.json`, not run |

## 5. In-game results in RAC2

Run on level 2, on Windows, at 60 ticks a second, so on an NTSC-U disc. Which of the two NTSC-U versions was not in the
log lines received. **PAL and the other NTSC-U version are untested.**

**Line collision works.** The ground was found on 8 of 8 sides, at the hero's height to 0.001 units. Walls were hit at
13 to 22 units on three sides, and a short line in empty air hit nothing.

**Missiles are cheap.** Each missile made one line test and moved one prop every tick.

| Missiles | Line tests, average | Worst | Moving props, average | Tick to tick |
|---|---|---|---|---|
| 0 | 0.1 us | 0.3 us | 0.0 us | includes one 2.9 s pause |
| 16 | 32.9 us | 158.5 us | 2.1 us | 16.65 ms, worst 20.49 |
| 32 | 56.5 us | 135.0 us | 2.7 us | 16.65 ms, worst 20.84 |
| 48 | 69.1 us | 129.4 us | 3.2 us | includes one 1.5 s pause |
| 64 | 80.9 us | 130.7 us | 3.7 us | 16.68 ms, worst 20.38 |

- 64 missiles use about 0.5% of a 16.7 ms tick, and the game kept its full 60 ticks a second.
- The two long pauses were single stalls. One came with no missiles at all, and 64 missiles had none, so missile count
  does not explain them. Their cause is not known. Opening the menu or leaving the window would do it.
- Not measured: target searches, splash damage, trails, explosions, or many enemies at once.

**RAC3's models show in RAC2.** All eight were copied from the prepared data and drawn at a believable size with
their pictures: V1, V4 with its three parts in the right places, the RYNOCIRATOR and both missiles. Two things look
wrong:

- **The guns' glowing parts are dark.** The export marks those vertices as glow ones, which the game draws unlit in a
  glow colour. A prop appears to draw them as ordinary dark surface. The backport has to draw the glow itself. How is a
  Stage 8 question.
- **The V2 missile is a flat purple shape.** It was drawn solid and 10 times too large on purpose. In RAC3 it is
  probably a glow, so it needs blending. To be checked against the spawn code.

The guns' barrels lie along the model's Y axis, while the V1 missile points along X. A held gun needs its own turn.

## 6. Still open

- Line collision on PAL and on the other NTSC-U version.
- The gun's place in Ratchet's hand.
- RAC3's own sounds. Each gun's item bank has a sound part on the disc. It was not decoded.
- Writing to the mod's folder on Android.
