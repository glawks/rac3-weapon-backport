# Nitro Launcher: results

**State: built as 0.25.0, checked outside the game, not seen in RAC2 yet.** Everything below was checked with tests and a stand-in, not in play.

| | V1 | V2 | V3 | V4 | V5 |
|---|---|---|---|---|---|
| Damage, RAC3 mode (authentic) | 10 | 12 | 15 | 20 | 40 |
| Damage, RAC2 mode (a third, adjusted) | 3 | 4 | 5 | 7 | 13 |
| V5's small shots, RAC3 / RAC2 mode | | | | | 10 / 3 |
| Most ammo | 8 | 8 | 10 | 10 | 12 |

1 round in a crate, 50 bolts each. Sold from the start. RAC3 gives it away: RAC3 mode sells it for 1 bolt (an approximation, as the vendor needs a price), RAC2
mode for 7,500 (adjusted).

## Checks
- `nitro_launcher_test` and `charges_test` at 50 and 60 ticks a second, `rac3_data_test` with made-up models, the framework's own registry, and the
  whole suite (22 tests).
- A stand-in that loads the built mod with made-up memory and fires at V1 to V5 through menus and level changes, on NTSC-U, PAL and the second NTSC-U
  disc. No crash and no broken number. It ran with this mod's own pictures.
- The mod itself has not read RAC3's files for this gun yet. By hand it was checked in the owner's data that they are all there, that both guns have
  a glowing part and three movements, and that the text fits the vendor.

## Differences from RAC3
1. No lock-on by hand and no distance set with L1: RAC2 has neither. The gun picks the enemy ahead by itself, as RAC3's does without a lock.
2. Price and place, RAC2 mode's damage, and the XP a kill gives (times 10) are chosen for RAC2.
3. What a blast reaches goes by bounding spheres. RAC3 asks its collision, in an order that is not known.
4. Each victim is hurt once by a blast and once by a cloud. RAC3 gets to the same by passing over hits that follow too closely.
5. No camera shake, no bending of the whole screen and no light on the surroundings at the Eruptor's blast. The bent light behind a gathering blast is there.
6. The pieces that RAC3 cuts out with a mask are made of small parts, as OpenRAC's renderer keeps no opacity of the picture so far.
7. The wreckage uses RAC2's own piece of debris.
8. The charge leaves from the end of the barrel as worked out from the gun's joints, and starts at a wall that is in between.
9. A charge keeps the upgrade level the gun had when it left.
10. On PAL it all runs with NTSC-U's numbers, at the same speed in seconds.
11. RAC3's special cases for two of its own levels are left out.

## To look at in RAC2
Whether the mark on the ground is where the charge lands. Where charges leave the barrel, and how the gun sits in the hand. The blast's size and look at V1,
V2 to V4 (acid) and V5, and the frame rate then. Whether anything on the HUD goes missing. Whether 3 to 13 damage feels right in RAC2 mode.
