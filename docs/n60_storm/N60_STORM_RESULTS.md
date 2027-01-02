# N60 Storm: results

**State: built as 0.28.0 and checked outside the game only. Not seen in RAC2 yet.** Values are in [the values](N60_STORM_RAC3_VALUES.md).

## Checks
- `bullets_test` and `n60_storm_test` with both discs' numbers, the framework's own registry, and the whole suite (28 tests).
- A stand-in that loads the built mod with made-up memory and fires at V1 to V5, through menus and level changes: NTSC-U, NTSC-U v2.00 and PAL, both
  balance modes. No crash, no broken number, no collision call outside of play.
- The mod read the effect pictures, icon, text and sounds from the owner's own files. All eight weapons' pictures together fit the room there is.
  Pictures of V1's, V2's, V4's and V5's shots were drawn from what it asks the game to draw, and looked at.
  **The guns' and the V5 bullet's models were not read**: that is first done on the owner's PC.

## Shared code that changed
The Shock Blaster's lightning, its rule for repeated hits and its drawing moved to `shared/`. In the stand-in it draws exactly the same as in 0.27.0, on NTSC-U and
PAL. The Annihilator and the Nitro Launcher now use one copy of `shapes.hpp`, unchanged, and `HeldProp` can take three colours.

## Differences from RAC3
1. The lock-on mod, which RAC3 adds at V3 with a wider cone, is left out.
2. What is within reach goes by bounding spheres. RAC3 asks its collision.
3. V1 to V4's bullets are not bent by the level's own gravity on round planets, as RAC3's `projectile_curve_update` does.
4. He holds and fires it with the movements of RAC2's Lancer. At V5 his other hand is on the gun, as in RAC3.
5. In first person it aims with the camera, and the light at the muzzle and the gun's lamp are not drawn, as they would fill the picture.
6. At most 800 quads are drawn at once, and the oldest embers go first.
7. The embers of a glance, the glares and the sparks are RAC2's own particles.
8. The rumble does not stop early when fire is let go. It is 8 ticks long.
9. RAC2 mode's damage, the vendor's place and the XP a kill gives are chosen.

[Kept as RAC3 has it](N60_STORM_BACKPORT_ANALYSIS.md): quick presses beat holding at V1 to V4, and V5's bullets can go through a thin wall to their enemy.

## To look at in RAC2
Whether shots leave the barrels, and the gun's model at each level. Bullets off walls from V2 on, and V5's homing, also near walls. The colour of the trail (yellow at V1,
orange at V2, red at V3 and V4). Lightning at V4 and V5. The frame rate while holding fire at V5. Whether the Shock Blaster, the Annihilator and the Nitro Launcher still
look as before. Whether 2 to 5 damage feels right in RAC2 mode.
