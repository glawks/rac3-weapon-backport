# Agents of Doom: results

**State: built as 0.32.1 and checked outside the game only. Not seen in RAC2 yet.** Values are in [the values](AGENTS_OF_DOOM_RAC3_VALUES.md).

## Corrected in 0.32.1
In 0.32.0 the framework refused this weapon at the start of the game, so it was nowhere to be found. It asked for the look of RAC2's Bomb Glove (item 12), and
`ProxyBackend::valid_presentation` lets a weapon borrow only the Lancer's (30) and the Gravity Bomb's (42), as the game has only those in every level. The tests used the
framework's list of weapons, which does not look at that, and the stand-in accepts everything.

Now it borrows the Lancer's look, like the other eleven. `Hero::hold_like` then copies six numbers (joint, hands and movements) from the Bomb Glove's row to the
framework's own, item 33, each tick in hand. It changes nothing if Ratchet's model lacks those movements, and he holds the glove as a gun then. `framework_registry_test` now
asks the framework about every weapon's look.

## Checks
- `agents_test` and `agents_of_doom_test` with both discs' tick rates, the framework's own registry, and the whole suite (36 tests).
- A stand-in that loads the built mod with made-up memory, a flat floor, walls and enemies, and throws at V1 to V5, through menus and level changes: NTSC-U,
  NTSC-U v2.00 and PAL, both balance modes. No crash, no broken number, no collision call outside of play, and the glove was held as a glove from the
  second tick on.
  **How they walk on a real level is not known.**
- With models made from both of the owner's discs, the mod read the glove, pod, agents with all ten movements, rocket, pictures, icon, text and sounds.
- Pictures of throws at V1, V3, V4 and V5 were drawn from what it asks the game to draw, from behind and from the side, and looked at.

## Shared code that changed
- `shared/gltf.cpp` can say where a joint is in a movement, and `shared/shapes.hpp` plays one.
- `shared/comet_art.hpp` was part of the Suck Cannon's looks, and `lob` in `shared/landing.hpp` part of the Infector.

In the stand-in all eleven older weapons draw exactly the same as in 0.31.0 (NTSC-U and PAL, RAC2 mode, own pictures).

## Differences from RAC3
1. **Walking** is this mod's own, and simpler. They find ground and walls with lines, where RAC3 pushes balls out of them, and look for a new way every 5 ticks.
   They walk through crates. Levels with their own gravity are left out: they stand upright everywhere.
2. Wandering ones stay away from edges. A leap always reaches the other side of a gap. In RAC3 it has one length and may end in the gap.
3. They go only for enemies in the picture, and touch one by 0.6 of its bounding sphere instead of its collision mesh.
4. One movement follows the other at once, without RAC3's blending, and the head does not turn by itself. The eyes sit beside the head's joint.
5. The comet's blast has the agent's own sound.
6. The small blast has 18 balls of fire at once instead of two generations. The Dread blast's rings and column have fewer pieces.
7. The jets are heard from the nearest flying agent only.
8. Camera shake and lights are left out.
9. Arm and hand are those of RAC2's Bomb Glove. Without RAC3's files he wears a glove of this mod's own.
10. XP comes from kills only.
11. RAC2 mode's numbers, the vendor's place and the XP a kill gives are chosen.

Kept from RAC3, though it may look odd: they ignore an enemy that stands much higher or lower than they do, and V4's or V5's share their rounds, so a new throw fills
them up for all.

## To look at in RAC2
That they are at the vendor. The glove on his hand, the swing of the arm, and whether the next weapon is held as before. Whether the agents walk well on stairs, slopes and bridges, and do not stand in the
ground or above it. Their movements. Whether they find enemies. V4's and V5's places beside him, also through doors. The Dread blast. The frame rate with eight of them.
