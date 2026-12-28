# Annihilator: results

**State: built as 0.24.0. The owner has fired V5 in RAC2; its homing is corrected in 0.25.1, which has not been seen there yet.** In 0.25.5 the glowing parts of the
rockets, mines and small rockets are no longer drawn black where RAC3's models are used; that has not been seen in RAC2 either, and whether those
models have such parts was not checked. Everything below was checked with tests and a stand-in, not in play.

| | V1 | V2 | V3 | V4 | V5 |
|---|---|---|---|---|---|
| Damage, RAC3 mode (authentic) | 25 | 30 | 40 | 55 | 70 |
| Damage, RAC2 mode (a third, adjusted) | 8 | 10 | 13 | 18 | 23 |
| Blast, RAC3 / RAC2 mode | 6 / 2 | same | same | same | same |
| Most ammo | 20 | 20 | 22 | 22 | 25 |

2 rounds in a crate, 20 bolts each. 150,000 bolts in RAC3 mode, 100,000 in RAC2 mode, from Dobbo.

## Checks
- `annihilator_test` and `shots_test` at 50 and 60 ticks a second, `rac3_data_test` with made-up models, the framework's own registry, and the whole suite.
- A stand-in that loads the built mod with made-up memory, a floor, walls and nine targets, and fires at V1 to V5 through menus and level changes:
  NTSC-U, PAL and the second NTSC-U disc. No crash and no broken number.
- The mod itself has not read RAC3's files yet. The numbers in it were read from the owner's data by hand.

## Differences from RAC3
1. Sold on Dobbo: RAC3's Tyhrranosis has no match. RAC2 mode's price and damage, and the XP a kill gives (times 10), are chosen for RAC2.
2. The rocket leaves from the end of the barrel as worked out from the gun's joints (values, section 9), and starts at a wall that is in between.
3. What a blast or a mine reaches goes by bounding spheres, the nearest first. RAC3 asks its collision, in an order that is not known.
4. No more than 40 mines and 40 small rockets at once.
5. The blast has no camera shake, no ring of bent light and no scorch mark. The mines have no shadow.
6. The wreckage uses RAC2's own piece of debris.
7. A mine's bounce is heard at most every 10 ticks, and only when it is more than a touch.
8. A rocket keeps the upgrade level the gun had when it left.
9. On PAL the smoke behind the small rockets is missing: RAC2's routine for it was not found there. Rumble and gun timing are NTSC-U's, scaled.
10. V5's small rockets share the enemies that are there, evenly, and one without a target looks again every 6 ticks. RAC3's code gives each enemy
   one small rocket, and each looks only once: the rest fly off. The owner saw that in 0.24.0 or 0.25.0 and reported it, so 0.25.1 changes it.

## To look at in RAC2
Where rockets leave the barrel, and how the gun sits in the hand. The mark after the lock. Whether mines bounce, roll to enemies and go off. V5's small rockets
finding enemies, and the frame rate while many fly. The blasts' size, V5's most of all. Icon, vendor and Weapons screen. Whether RAC2 mode's damage feels right.
