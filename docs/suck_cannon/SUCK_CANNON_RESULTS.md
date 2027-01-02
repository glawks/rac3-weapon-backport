# Suck Cannon: results

**State: built as 0.31.0 and checked outside the game only. Not seen in RAC2 yet.** Values are in [the values](SUCK_CANNON_RAC3_VALUES.md).

## Checks
- `vortex_test` and `suck_cannon_test` with both discs' tick rates, the framework's own registry, and the whole suite (34 tests).
- A stand-in that loads the built mod with made-up memory, enemies, crates and bolts, and sucks and shoots at V1 to V5, through menus and level changes: NTSC-U,
  NTSC-U v2.00 and PAL, both balance modes. No crash, no broken number, no collision call outside of play, and no thrown moby left over. **How the real
  enemies take it is not known.**
- The mod read the effect pictures, icon, text and sounds from the owner's own files. Pictures of sucking and shooting at V1, V2, V3 and V5 were drawn from what it
  asks the game to draw, from behind and from the side, and looked at. **The gun models were not read**: that is first done on the owner's PC.

## Shared code that changed
- `shared/game_crates.hpp` was the Rift Inducer's `crates.hpp`. Both weapons use it.
- `shared/game_quads.hpp` has 512 KB for all weapons' pictures instead of 256. With RAC3's pictures the eleven weapons no longer fitted.

In the stand-in all ten older weapons draw exactly the same as in 0.30.0 (NTSC-U and PAL, RAC2 mode, own pictures).

## Differences from RAC3
1. **Which enemies are small** goes by health and size. The log names each kind once, with its health, its size and whether it may be taken, to set the limits by.
2. **The HUD** shows what is inside as ammo. RAC3 has a gauge and a message for each thing.
3. Ammo from RAC2's ammo crates counts as a crate inside. RAC3 gives this gun none.
4. What is inside is gone in the next level. In RAC3 the list lies in the level's own memory, which says the same.
5. A thrown enemy or crate is a moby the mod moves. Where the level has no model of it, this mod's own crate flies.
6. After a bounce a shot stays in front of the wall. RAC3 puts it behind it for a tick.
7. A broken ammo crate leaves bolts, but no ammo.
8. The bending of the picture in the vortex, the burning mark of V3 and V4 and the lock-on mod are left out.
9. Only the half of the vortex that faces the camera is drawn. Which half RAC3 draws is not settled.
10. Green and yellow puffs at V1 and V2 move in one way instead of three phases. At most 900 quads are drawn at once.
11. XP comes from kills only, also for an enemy that is taken in.
12. RAC2 mode's numbers, the vendor's place and the XP a kill gives are chosen.

RAC3 plays no sound when a shot other than a crate ends, and has no empty click for this gun. It is the same here.

## To look at in RAC2
Which enemies it takes, and whether some should be added or left out. Whether they and crates come in and go out again with their own models. Whether bolts fly to him.
Anything odd in the level after enemies were taken. Whether the ammo shown is right, also in the next level. Both gun models and the sucking movement. The frame rate while
it sucks.
