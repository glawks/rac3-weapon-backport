# Infector: results

**State: built as 0.29.0 and checked outside the game only. Not seen in RAC2 yet.** Values are in [the values](INFECTOR_RAC3_VALUES.md).

## Checks
- `blobs_test` and `infector_test` with both discs' numbers, the framework's own registry, and the whole suite (30 tests).
- A stand-in that loads the built mod with made-up memory and fires at V1 to V5, through menus and level changes: NTSC-U, NTSC-U v2.00 and PAL, both balance modes.
  No crash, no broken number, no collision call outside of play. Made-up enemies hit the hero in their updates: every hit of an infected one while it had a
  prey went to another enemy, and after each update the hero was as before to the byte. **How RAC2's real enemies take it is not known.**
- The mod read the effect pictures, icon, text and sounds from the owner's own files. Pictures of V1's, V2's, V4's and V5's shots were drawn from what it
  asks the game to draw, and looked at. **The guns' and the blob's models were not read**: that is first done on the owner's PC.

## Shared code that changed
`find_landing` moved from the Nitro Launcher to `shared/landing.hpp`. In the stand-in the Nitro Launcher, the N60 Storm, the Annihilator and the Shock Blaster draw exactly the
same as in 0.28.0 (NTSC-U, RAC2 mode). The mod now asks OpenRAC for its call around each moby's update and hooks `rac2.combat.post_hit`, only while the Infector is switched on.

## Differences from RAC3
1. Enemies fight each other by standing the hero in for their prey, see [the assessment](INFECTOR_COMPATIBILITY_ASSESSMENT.md). What they do to each other is what RAC2 has them do to him.
2. An infected enemy with nobody else within 40 units is left as it is until it dies, and may still attack the hero meanwhile.
3. XP comes from kills only, the infected enemies' included. RAC3 gives it as an enemy is infected.
4. The gas on the ground uses the smoke picture, as RAC3's own was not on the level that was read. The ring of a burst is a flat picture, not a model.
5. The lock-on mod, camera shake and the wider radius on one of RAC3's levels are left out. Shots are not bent on round planets.
6. He holds and fires it with the movements of RAC2's Lancer, with both hands on it.
7. In first person the muzzle's spray and smoke are not drawn when they are right before the camera.
8. At most 900 quads are drawn at once. Sparks fall through the ground.
9. RAC2 mode's numbers, the vendor's place and the XP a kill gives are chosen.

## To look at in RAC2
Whether infected enemies go for each other, which kinds do not, and whether anything odd happens to Ratchet or the camera meanwhile. Whether blobs bounce and turn to enemies.
V5's mark on the ground against where the bomb lands. The guns' and the blob's models. The frame rate at V5. Whether infections last long enough in RAC2 mode.
