# Flux Rifle: results

**State: built as 0.33.0 and checked outside the game only. Not seen in RAC2 yet.** Values are in [the values](FLUX_RIFLE_RAC3_VALUES.md).

## Checks
- `flux_rifle_test` and `rifle_test` with both discs' tick rates, the framework's own registry, and the whole suite (38 tests).
- A stand-in that loads the built mod with made-up memory, a flat floor and enemies, looks through the scope, zooms and shoots at every level, through menus and level
  changes: NTSC-U, NTSC-U v2.00 and PAL, both balance modes. No crash, no broken number, no collision call outside of play. The picture's width, the turn speeds and the
  detail of distant things were back to RAC2's own at the end.
- With models made from both of the owner's discs, the mod read the gun, pictures, scope, icon, text and sounds.
- Pictures of the trail, the flash, the scope and the beam were drawn from what it asks the game to draw, and looked at. The gun in his hand was not.

## Shared code that changed
- `fan` in `shared/quad_art.hpp` was part of the Shock Blaster's looks.
- `Hero::through_scope()`, and `draw_under_hud` for weapons. `src/mod.cpp` draws in two layers, under and over the HUD.

In the stand-in all twelve older weapons draw exactly the same as in 0.32.1 (NTSC-U and PAL, RAC2 mode, own pictures).

## Differences from RAC3
1. **Two hits of a scoped shot.** RAC2 keeps only the strongest hit an enemy takes in a tick, so where shot and beam meet the same one at once, the beam's waits a tick. Both count.
2. From V2 on the beam takes the first enemy and the next thing behind it. RAC3 looks up to six times.
3. The lock-on mod is left out.
4. The lens does not bend the picture at its edge.
5. **The beam.** Near the eye RAC3 multiplies its picture with the same picture moved on. This draws the single picture that comes closest to that product, so it flickers less.
6. The spark pictures of V1 and V3 and the rays of the flash are approximations.
7. The shot has one of five pitches instead of any.
8. V4's and V5's blast has similar fire and smoke, but not the same pieces. Camera shake is left out.
9. The zoom begins and ends at once.
10. On wide screens the frame stays round, with its edge colour at the sides.
11. Without RAC3's files he holds the Lancer, which stays visible in the scope.
12. XP comes from kills only. RAC2 mode's numbers, the vendor's place and the XP a kill gives are chosen.

## Found on the way
The Shock Blaster's V5 beam comes from the same RAC3 function, `fx_beam_rings`, and adds all its layers in full, as this beam did at first. So it is probably brighter and
thicker than RAC3's. It was left as it is, because that build is waiting for the owner's test.

## To look at in RAC2
That first person shows the scope, and that R1 and R2 zoom. That camera, turning and distant things are as before after looking away, changing weapon, opening a menu and dying. Whether the gun is out of the
picture while he looks. Whether the beam is too bright: it covers the lower part of the view for about a third of a second. Whether both hits count. The gun in his hand, and
the place of the flash at its muzzle. The mark over an enemy. The frame on a wide screen.
