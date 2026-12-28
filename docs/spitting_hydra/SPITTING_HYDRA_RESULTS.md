# Spitting Hydra: results

**State: 0.26.0 was fired in RAC2 by its owner, who compared it with RAC3 in pictures. 0.26.1 brings its looks closer and is not seen in RAC2 yet.**
Values are in [the values](SPITTING_HYDRA_RAC3_VALUES.md).

## 0.26.1: what the pictures showed
| Seen | Cause | Now |
|---|---|---|
| Ratchet holds it in one hand, in RAC3 in both | the borrowed look's row says one hand | both: RAC2 has that pose for its own guns (`item_hands`, hero +0x22BB) |
| The charge is a smooth, pale ball, in RAC3 cloudy and a deeper blue | RAC2's particle of that kind has other pictures | drawn by this mod with RAC3's own particle pictures 33 and 34 |
| The rays are flat white bars, in RAC3 thin with a red tip | drawn with the arcs' picture | RAC3's own particle picture 25, as strong at both ends as there |

How large RAC3 draws the glow, and that its covering layers come after its adding ones, is **measured in the owner's RAC3 picture** of a full charge:
the code that draws particles is not readable yet. Without RAC3's data this mod's own pictures of all three are used.

The rings and the bolt right after a shot were in a RAC2 picture and not in the RAC3 one. RAC3's code draws both for the first 15 ticks, so they stay.

## Checks
- `spitting_hydra_test` and `storm_test` with both discs' numbers, `rac3_data_test` with made-up models, the framework's own registry, and the whole
  suite (24 tests).
- A stand-in that loads the built mod with made-up memory, holds and lets go at V1 to V5, through menus and level changes: NTSC-U, NTSC-U v2.00 and PAL,
  both balance modes. No crash, no broken number, no collision call outside of play. The other weapons but the RY3NO ran in it again on NTSC-U.
- The effect pictures, icon, text and sounds were read from the owner's disc files by the weapon's own code. **The guns' models were not**: that is first done
  on the owner's PC.
- The stand-in has no lightning, so the bolt to a near enemy was not drawn there. The Rift Ripper's, which has the same code, was seen in RAC2 before the move.

## Differences from RAC3
1. A target it holds is struck also when the line to it meets nothing. RAC3 strikes nothing then.
2. What is within reach of a strike goes by bounding spheres. RAC3 asks its collision.
3. Hits are posted as RAC2's own kinds of hit, and crates as RAC3 hits them.
4. RAC3 draws the marks over everything. Here a wall or another enemy in front can hide one.
5. While he fires on the move, his arms move as with RAC2's Lancer, whose movements the gun borrows.
6. The muzzle and the place the charge's arcs end are worked out from the guns' joints.
7. In first person it aims with the camera, as this mod's other weapons do.
8. RAC2 mode's damage and price, the planet that sells it, and the XP a kill gives are chosen.

Kept as RAC3 has it: half the damage to a near enemy at V3 and V4 ([why](SPITTING_HYDRA_BACKPORT_ANALYSIS.md)), and that PAL has NTSC-U's counts of ticks,
so all takes a fifth longer there.

## To look at in RAC2
Whether marks appear on enemies while fire is held, and turn red when full. Whether the arcs leave the barrel and reach each marked enemy. The gun in both
hands: standing, walking, firing, and that RAC2's own guns are held as before after a change of weapon. The glow and the rays while charging. V5 near walls, and the frame rate then. Whether 3 to 7 damage feels right in RAC2 mode, and V3 and V4 up close.
