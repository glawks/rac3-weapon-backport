# Disc Blade Gun: results

**State: built, and fired in RAC2 by the owner on 2026-12-25 (gun, icon and mark seen).** The rest was checked with tests and a stand-in.

**Corrected in 0.25.3:** discs flew off high when a crate was marked. RAC3's `disc_blade_update` calls `gun_target` with 0 for its last argument,
which leaves crates out; this mod marked them. The disc then got the steep throw meant for an enemy (60.5 degrees) without the homing that
brings it down. In the stand-in it rose 18 units over its target; now it takes the throw without a target, 22.5 degrees and falling, which
rises 2. With an enemy marked it goes up a little and curves down onto it, as before and as in RAC3.

## What there is
- The Disc Blade Gun, the Multi-Disc Gun at V5, as a weapon of its own in `src/weapons/disc_blade/`, with its own switch, balance, ammo and XP.
- Discs that bounce, home, claim enemies, hurt and split as `blade_disc_update` has them, on NTSC-U's or PAL's own numbers.
- RAC3's guns with their glow, disc, pictures, sounds, icon and vendor text from the player's own data, each with a stand-in of the mod's own.
  Without RAC3 the hero holds RAC2's Lancer.

| | V1 | V2 | V3 | V4 | V5 |
|---|---|---|---|---|---|
| Damage, RAC3 mode (authentic) | 25 | 30 | 35 | 40 | 45 |
| Damage, RAC2 mode (a third, adjusted) | 8 | 10 | 12 | 13 | 15 |

25 discs at every level, 2 in a crate, 10 bolts each. 175,000 bolts in RAC3 mode, 115,000 in RAC2 mode, from Joba.

## Checks
- `disc_blade_test`, `discs_test`, and the whole suite with the weapon hooked in.
- A stand-in that loads the built mod with made-up memory, a floor, walls and nine targets, and fires at V1 to V5 through menus and level changes:
  NTSC-U and PAL. No crash, no broken number, no sound left on, at most 28 props.
- RAC3's files were checked in place for what the mod asks of them. The mod itself has not read them yet.

## Differences from RAC3
1. Sold on Joba: RAC3's Obani Gemini has no match. RAC2 mode's price and damage, and the XP a kill gives (times 10), are chosen for RAC2.
2. Hits go by each target's bounding sphere. RAC3 asks its collision, which RAC2 lacks in this form.
3. The enemy a disc has just hit comes last when it looks for the next. RAC3's order is not known: `ball_damage` is not decompiled.
4. In first person the target is the best one within the 0.98 RAC3 asks for (a cosine), up to 150 units off.
5. The glares of a bounce are RAC2's lines of light. They do not fall, and fade in their own time.
6. V4's blast has no camera shake and no ring of bent light. Its ring of flame looks for a surface in six directions, not all round.
7. Only the six nearest discs hum, so that V5 leaves voices for the rest.
8. RAC3's other sound for metal enemies is not used: which of RAC2's are metal is not known.
9. A disc split off starts to fly one tick later.

## To look at in RAC2
How the gun sits in the hand and where the discs leave it. V1's throw, up and down onto the target. Bounces off slopes. V3's way from enemy to
enemy. V5's splitting and the frame rate with 15 discs. The blasts' size. Icon, vendor and Weapons screen. Whether RAC2 mode's damage feels right.
