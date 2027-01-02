# Plasma Whip: results

**State: built as 0.30.0 and checked outside the game only. Not seen in RAC2 yet.** Values are in [the values](PLASMA_WHIP_RAC3_VALUES.md).

## Checks
- `whip_test` and `plasma_whip_test` with both discs' tick rates, the framework's own registry, and the whole suite (32 tests).
- A stand-in that loads the built mod with made-up memory and swings, slams and throws at V1 to V5, through menus and level changes: NTSC-U, NTSC-U v2.00 and PAL,
  both balance modes. No crash, no broken number, no collision call outside of play, and the handle is back in the hand at the end. The stand-in only acts out
  Ratchet's strikes. **How his real animations swing the rope is not known.**
- The mod read the effect pictures, icon, text and sounds from the owner's own files. Pictures of V1's, V3's, V4's and V5's swings, slams and throws were drawn from
  what it asks the game to draw, and looked at. **The handle's and the links' models were not read**: that is first done on the owner's PC.

## Shared code that changed
`shared/shapes.hpp` can tint a prop, `shared/hero.hpp` can hold a weapon as the wrench, and the mod reads the pad's buttons while the Plasma Whip is switched on. In the
stand-in the Nitro Launcher, the N60 Storm, the Annihilator and the Shock Blaster draw exactly the same as in 0.29.0 (NTSC-U, RAC2 mode).

## Differences from RAC3
1. His swings and his slam are RAC2's own for the wrench. RAC2 may count them in its wrench statistics, and its slam also does its own small hit under him.
2. **The throw** has the pose of a shot and leaves at once. RAC3 has him throw it as the wrench, and it leaves at that animation's frame 33.
3. A thrown handle does no damage of its own, only the rope. RAC3's also does the wrench's within 0.4 units.
4. A thrown handle is not carried along by a moving platform.
5. Camera shake, help texts and the rules for round planets are left out.
6. Only the first link that touches something in a tick throws all 30 embers, the others 6. The hit's sound comes at most every 6 ticks.
7. The marks on walls, the smoke's life and the ring of a burst are close to RAC3's, not the same. At most 900 quads are drawn at once.
8. XP comes from kills only.
9. RAC2 mode's numbers, the vendor's place and the XP a kill gives are chosen.

## To look at in RAC2
Whether Ratchet swings, chains three swings and slams. How the rope follows his hand, at rest and in a swing. Whether R1 and fire throws it, and whether the handle leaves the
hand and comes back. The handle's and the links' models. Anything odd with the wrench after using the whip. The frame rate at V5.
