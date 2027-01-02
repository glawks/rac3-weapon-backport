# Qwack-O-Ray: results

**State: built as 0.35.0 and checked outside the game only. Not seen in RAC2 yet.** Values are in [the values](QWACK_O_RAY_RAC3_VALUES.md).

## Checks
- `qwack_o_ray_test` and `flock_test` with both discs' tick rates, the framework's own registry, and the whole suite (42 tests).
- A stand-in that loads the built mod with made-up memory, a flat floor and enemies, and holds the ray on them at every level, through menus and level changes: NTSC-U, NTSC-U v2.00 and PAL,
  both balance modes. No crash, no broken number, no collision call outside of play, no sound left on. Enemies were taken out and the ducks hurt others.
- With models made from both of the owner's discs, the mod read the guns, ducks, egg, feather, pictures, icon, text and sounds.
- Pictures of the ray and the effects at every level were drawn from what it asks the game to draw, and looked at, and so were the ducks' models. The gun in his hand was not.

## Shared code that changed
- `shared/approach.hpp` is new: functions moved as they were out of the Agents of Doom's walker.

In the stand-in all fourteen older weapons draw exactly the same as in 0.34.0 (NTSC-U and PAL, RAC2 mode, own pictures).

## Differences from RAC3
1. **The counter shows 1** instead of no ammo, as the framework has no weapon with upgrades and without ammo. Nothing uses it up.
2. **Ducks are not creatures of the game.** Nobody can hit them. They keep to the ground and stop at walls by lines to the level's collision.
3. A thirteenth duck ends the oldest one. RAC3 ends any one of them.
4. Bosses, and whoever RAC2's Sheepinator leaves alone, cannot be turned.
5. V4's and V5's ducks see only enemies that are in the picture. V4's do not run at crates.
6. The bar at the right has a plain frame. RAC3's is a picture of its HUD.
7. Lights, and the bent light about V5's stars, are left out. Puffs, scraps and flat feathers of a duck's end are close, not exact.
8. RAC2 mode's numbers, the vendor's place and the XP a kill gives are chosen.
9. RAC3's three levels past V5 are left out, as in the other weapons.

As in RAC3: V1's ducks neither quack nor lay eggs, and the ray itself never hurts.

## To look at in RAC2
Whether enemies vanish cleanly, with XP and bolts, those of several parts too. How long it takes in RAC2 mode. Whether the ray starts at the gun's mouth and follows the gun. The bar, also on a wide screen.
Ducks on slopes, stairs, lifts and bridges, and their size. Whether V4's reach enemies, and V5's flies beside him and comes back. The gun in his hand, and V5's. Brightness of V5's ray. The frame rate with twelve ducks.
