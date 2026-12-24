# Rift Inducer: second read of RAC3's data

Read on 2026-12-24 on BOOK-K33HSJAS93, in place and read-only, from the same NTSC-U data (SCUS_973.53) as
`RIFT_INDUCER_RAC3_VALUES.md`. No RAC3 file left the computer. Numbers are from level 1's `level.bin`.
The check word at 0x1DDA60 reads (0, -0.7, 0, 1), as it should.

## 1. Lightning, 0x1DD438 to 0x1DD48F

PAL names are 0x40 lower. "Bytes" are as stored.

| NTSC-U | Bytes | Float | Whole number |
|---|---|---|---|
| 1DD438 | 00000000 | 0 | 0 |
| 1DD43C | 20407f7f | - | 0x7F7F4020 |
| 1DD440 | 7f7f7f7f | - | 0x7F7F7F7F |
| 1DD444 | cdcccc3c | 0.025 | |
| 1DD448 | cdcccc3c | 0.025 | |
| 1DD44C | 00002041 | 10 | |
| 1DD450 | 00000000 | 0 | |
| 1DD454 | cdcc4c3e | 0.2 | |
| 1DD458 | cdcccc3d | 0.1 | |
| 1DD45C | 00002041 | 10 | |
| 1DD460 | ac874d3f | 0.802851439 | |
| 1DD464 | aead7e3f | 0.994837642 | |
| 1DD468 | 7077563d | 0.0523599982 | |
| 1DD46C | 7077563e | 0.209439993 | |
| 1DD470 | 0000403f | 0.75 | |
| 1DD474 | 0000003f | 0.5 | |
| 1DD478 | 80000000 | | 128 |
| 1DD47C | 80000000 | | 128 |
| 1DD480 | 40000000 | | 64 |
| 1DD484 | 40000000 | | 64 |
| 1DD488 | cdcc4c3e | 0.2 | |
| 1DD48C | 0f000000 | | 15 |

## 2. The other words

| NTSC-U | Bytes | Value |
|---|---|---|
| 1DDA18 | 30000000 | 48 |
| 1DDA1C | 20000000 | 32 |
| 1DDA20 | 1010ff60 | 0x60FF1010 |
| 1DDA24, 28, 2C | 00000000 | 0 |
| 1D7C90 | 0000003f | 0.5 as a float |
| 1D7C94 | 00008041 | 16.0 as a float |
| 1D7C98 | 02000000 | 2 |
| 1D7C9C | 02000000 | 2 |

**The sprites' corner table is at 0x1D7C50**, not 0x1D7C90 (read later the same day, level 1). Sixteen floats:

| Corner | At | x, y, z, filler | Bytes |
|---|---|---|---|
| 1 | 1D7C50 | 0, -1, 1, 1 | 00000000 000080bf 0000803f 0000803f |
| 2 | 1D7C60 | 0, -1, -1, 1 | 00000000 000080bf 000080bf 0000803f |
| 3 | 1D7C70 | 0, 1, 1, 1 | 00000000 0000803f 0000803f 0000803f |
| 4 | 1D7C80 | 0, 1, -1, 1 | 00000000 0000803f 000080bf 0000803f |

## 3. Does the mod read the real files?

The mod's own `rac3_assets` for the Rift Inducer, from 097cd52, was compiled and run on the laptop against the real
data. Comments and indentation were removed on the way, and each file was checked by its hash. **`rac3_data_test` itself was not run**, because
that computer's workspace cannot reach GitHub. So the RY3NO's part was not checked. The mod's own fallback pictures were left out.

**All eight parts say "RAC3's own":** effects, both guns, both sets of menu pictures, icon, description, sounds.
Description: "The Rift Inducer creates small black holes that suck enemies into another dimension."

### Sounds

All 48,000 a second. None is silent, and none reaches full scale (32,767).

| File | Length | Peak | Average loudness (RMS) |
|---|---|---|---|
| shot, shot_v5 | 1.07 s | 16262 | 4007 |
| empty, empty_v5 | 0.33 s | 12201 | 1722 |
| open (loop) | 6.00 s | 30317 | 6275 |
| swallow | 0.55 s | 21074 | 4549 |
| close | 1.07 s | 21769 | 3523 |

`shot` and `shot_v5` are byte for byte the same file, and so are `empty` and `empty_v5`. The loop keeps an even loudness.
Nobody has listened to them.

### Icon

32 by 32, 65% opaque, all one light grey (132 to 138), as the RY3NO's is. Its shape is a clean, round, open ring around a filled
blob, not noise. Whether it is the right picture was not confirmed by eye.

### Effect pictures

All 12 are valid: 64 by 64, but 63 is 128 by 64, 65 is 128 by 128 and 77 is 32 by 32. Their shapes fit their use: 11 a soft
glow, 49 a small star, 54 a ring, 63 a flame, 65 a star with long rays, 71 a filled disc. The colour order is right: neighbouring points differ far less than
with the palette in plain order. **77, the lens mask, is not a ramp over its whole height:** opaque nearly everywhere, fading only in the
first few rows.

### Guns

| | V1 | V2 | V3 | V4 | V5 |
|---|---|---|---|---|---|
| Triangles in the mod's model | 1212 | 1380 | 1500 | 1676 | 1502 |
| of those glowing | 128 | 128 | 134 | 134 | 94 |

- V2, V3 and V4 each add their part: 168, 120 and 176 triangles. All the five menu pictures show a large, whole object that fills
  the frame (53 to 58% opaque), and V2 to V4 each differ from the one before.
- Clips 0, 1 and 2 last 0.3667, 0 and 0.3667 s, for all five. Unfold and recoil are both 0.3667 s.
- The pictures were judged from a coarse text version. **That the gun stands upright was not confirmed.**

**Found: the guns' chrome layer is a second mesh, which the mod's code does not handle.** `moby_7271.glb` has `moby_7271_metal`, 120
triangles, and `moby_6250.glb` has `moby_6250_metal`, 546, both with the picture `metal_chrome`. Every one of those triangles lies
exactly on one of the main mesh, so no surface is missing. But `Model` only looks at mesh 0, so:

- the menu pictures leave the chrome out, and
- `keep()` does not remove it, so by the code both the `_body` and the `_glow` file still have the whole chrome mesh. If OpenRAC draws every
  mesh of a file, the chrome is drawn twice in the hand, once with the glow's tint. Not seen, only worked out.

The RY3NO's guns (6257, 7649) have one mesh each, so this is new with this weapon.

## 4. Not read or not confirmed

- PAL's values.
- `rac3_data_test`, and with it the RY3NO's files.
- By eye: the icon's picture, the guns upright. By ear: the sounds.

## 5. Done with it, in 0.20.1

- V5's bolts have the numbers of section 1 ([Stage 4](RIFT_INDUCER_STAGE4_RESULTS.md)).
- The chrome mesh is left out of the `_glow` file, so it is drawn once, with the gun. The menu pictures still show the gun without its shine.
- The mod's own lens mask fades over its first eighth, as RAC3's does over its first rows.
- Sprites and rings have the size of the table at 0x1D7C50 (0.20.2), where RAC2's own table was used before.
