# Shock Blaster: results

**State: built as 0.27.0 and checked outside the game only. Not seen in RAC2 yet.** Values are in [the values](SHOCK_BLASTER_RAC3_VALUES.md).

## Checks
- `blaster_test` and `shock_blaster_test` with both discs' numbers, the framework's own registry, and the whole suite (26 tests).
- A stand-in that loads the built mod with made-up memory and fires, charges and lets go at V1 to V5, through menus and level changes: NTSC-U, NTSC-U v2.00
  and PAL, both balance modes. No crash, no broken number, no collision call outside of play. The other weapons ran in it again on NTSC-U.
- The mod read the effect pictures, icon, text and sounds from the owner's own PAL and NTSC-U files. All weapons' pictures together fit the room there is.
  Pictures of V1's, V2's, V4's and V5's shots, the charge and the beam were drawn from what it asks the game to draw, and looked at.
  **The guns' models were not read**: that is first done on the owner's PC.

## Shared code that changed
`GameQuads` keeps each of RAC3's pictures once for all weapons, as there was no room for this weapon's own copies. If a picture of an **older** weapon looks
wrong in 0.27.0, look there first.

## Differences from RAC3
1. The lock-on mod is left out.
2. The bending of the picture and the shaking camera at a shot are left out, as with this mod's other weapons.
3. The beam's two moving layers are plain added light. RAC3 multiplies them with how opaque the frame is, which OpenRAC does not keep.
4. What is within reach goes by bounding spheres. RAC3 asks its collision.
5. He holds and fires it with the movements of RAC2's Lancer, which the gun borrows, not as a shotgun.
6. V1 to V4's muzzle and the place V5's beam is seen to start are worked out from the guns' joints.
7. In first person it aims with the camera, and a pellet's tail is cut off in front of the eye.
8. At most 800 quads are drawn at once, and the oldest flames go first. With more than 6 bolts of lightning each has half the points.
9. The embers where a pellet ends have RAC2's own particle picture.
10. Which way some fans of light face is not certain from the code.
11. RAC3 allows one ball of lightning only in its arenas. That rule is left out.
12. RAC2 mode's damage and price, the vendor's place and the XP a kill gives are chosen.

[Kept as RAC3 has it](SHOCK_BLASTER_BACKPORT_ANALYSIS.md): the beam hurts each enemy once, and PAL's double shot at V2 to V4.

## To look at in RAC2
Whether shots leave the barrel at V1 to V4. The white flash at the muzzle, and the frame rate with many pellets. The charge from V2 on, and the beam at V5, also
through walls. Lightning between enemies at V4 and V5. How far enemies are thrown. Whether the HUD stays. Whether the other weapons' effects look as before. Whether 3 to
8 damage feels right in RAC2 mode.
