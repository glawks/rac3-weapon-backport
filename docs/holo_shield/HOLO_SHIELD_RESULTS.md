# Holo Shield Glove: results

**State: built as 0.34.0 and checked outside the game only. Not seen in RAC2 yet.** Values are in [the values](HOLO_SHIELD_RAC3_VALUES.md).

## Checks
- `holo_shield_test` and `shields_test` with both discs' tick rates, the framework's own registry, and the whole suite (40 tests).
- A stand-in that loads the built mod with made-up memory, a flat floor and enemies that shoot, and throws shields at every level, through menus and level changes: NTSC-U, NTSC-U v2.00 and PAL,
  both balance modes. No crash, no broken number, no collision call outside of play. Shots whose way led through a shield ended there, told by the game's own mesh format.
  Every hidden moby was gone at the end.
- With models made from both of the owner's discs, the mod read the gloves, shield, pictures, icon, text and sounds.
- Pictures of the shields at every level were drawn from what it asks the game to draw, and looked at. The glove on his hand was not.

## Shared code that changed
- `shared/gate.hpp` serves several weapons at once. The Infector's use of it changed with it.
- `Shapes::show` takes a colour and how see-through, `Hero` knows his health.

In the stand-in all thirteen older weapons draw exactly the same as in 0.33.0 (NTSC-U and PAL, RAC2 mode, own pictures).

## Differences from RAC3
1. **XP comes from kills only.** RAC3 also gives some for each hit a shield stops: 1, 3, 9 and 18 points at V1 to V4. The framework has no call for that, and a framework change needs the owner's word.
   So the glove levels slowly here. The framework's developer settings can raise a level for a test.
2. **What a shield stops.** In RAC3 each enemy's shot says so itself. Here it is whatever moves, lives not and did not appear beside Ratchet.
3. An enemy that hurts him without a shot, from more than 4 units away and through a shield, is stopped too. Blasts pass shields, as in RAC3.
4. Where a level has nothing to make the hidden moby of, a shot that crosses a shield vanishes without its blast.
5. The turning light in the wall is 18 pictures made at load, blended into each other.
6. Lights, shadows, and a flash while it unfolds that RAC3 puts at a wrong place are left out.
7. RAC3's fold lets a number run past zero, so a glow flares up in the last sixth of a second. That is kept.
8. On PAL, four gifts of health use up a shield just before its first drain, so it hurts nobody if he takes them all. This follows from RAC3's times rounded as in the other weapons.
9. RAC2 mode's numbers, the vendor's place and the XP a kill gives are chosen.

## To look at in RAC2
Whether shields stop the shots of all enemies, and whether any shot of his own stops there. Whether the shots go off at the shield. Shields on slopes, lifts and bridges. Anything odd with crates while
shields stand. Whether he gets health from V2 on, and the HUD shows it. The glove on his hand, and V5's. The brightness of V5's wall. The frame rate with four shields.
