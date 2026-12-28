# Nitro Launcher: results

**State: built as 0.25.0, seen working in RAC2 by the owner. The crash on Grelbin (see below) was fixed in 0.25.2. 0.25.4 brings V1's looks closer to RAC3's, and the owner has seen both work in RAC2 (2026-12-28; which build and upgrade levels was not said).** The
checks below were made with tests and a stand-in, not in play.

| | V1 | V2 | V3 | V4 | V5 |
|---|---|---|---|---|---|
| Damage, RAC3 mode (authentic) | 10 | 12 | 15 | 20 | 40 |
| Damage, RAC2 mode (a third, adjusted) | 3 | 4 | 5 | 7 | 13 |
| V5's small shots, RAC3 / RAC2 mode | | | | | 10 / 3 |
| Most ammo | 8 | 8 | 10 | 10 | 12 |

1 round in a crate, 50 bolts each. Sold from the start. RAC3 gives it away: RAC3 mode sells it for 1 bolt (an approximation, as the vendor needs a price), RAC2
mode for 7,500 (adjusted).

## Checks
- `nitro_launcher_test` and `charges_test` at 50 and 60 ticks a second, `rac3_data_test` with made-up models, the framework's own registry, and the
  whole suite (22 tests).
- A stand-in that loads the built mod with made-up memory and fires at V1 to V5 through menus and level changes, on NTSC-U, PAL and the second NTSC-U
  disc. No crash and no broken number. It ran with this mod's own pictures.
- The mod itself has not read RAC3's files for this gun yet. By hand it was checked in the owner's data that they are all there, that both guns have
  a glowing part and three movements, and that the text fits the vendor.

## The crash on Grelbin (0.25.1, fixed in 0.25.2)
- Seen: after a debug warp to Grelbin with this gun in hand, the game stopped as the menu with the Weapons screen opened ("read at game address 0x02004D50").
- Where: `CollLine`, called by `GameWorld::line`, from `Session::muzzle`, from this gun's trigger.
- Why: the framework runs a weapon's trigger every tick it is in hand, in menus too. This gun looks for its muzzle and landing place every tick, so it asked the
  game's collision while a menu was up. That the menu had by then reused the level's collision memory is an inference: the report does not show that memory.
- The other four weapons made the same kind of call, less often (the stand-in counted it for all five). None had crashed from it that we know of.
- Fix: `Session::playing()` is asked first in each weapon's trigger, and is false in menus, scenes and until the weapons are set up for a new level. As a
  second guard, `GameWorld::line` and `GameBounce::sweep` meet nothing outside of play or with a place that is not a number.
- Why the checks missed it: the stand-in called the trigger in play only. It now does so in every phase, changes level with shots in the air, and counts
  collision calls outside of play: 0 for all five weapons on three discs.

## Compared with films of both games (0.25.4)
The owner filmed V1 in RAC3 and in RAC2, both in OpenRAC. V2 to V5 have not been compared.

| Seen in RAC2 | Why | Now |
|---|---|---|
| A large blue ball while a blast gathers, with dark and bright shards | The three discs of light `nitro_blast_implosion_draw` asks for (`fx_masked_disc`). RAC3's film has none of them. The shards were the discs hiding parts of the bent light | V1 to V4: left out, to look like the film. RAC3's code does ask for them, so a console may show them. V5's stay |
| The level bends little | It stood behind the blast and at most 3/4 strong. RAC3's stands 2 to 3 units nearer to the eye (its `vec_sub_ba(d, a, b)` is a - b) and at full strength | As RAC3's code. It hides nothing, by the game's own `VU1_addGSregister` |
| The charge's stripes are black | OpenRAC marks what glows, and paints a mod's marked parts black | Drawn as bright as its picture (approximation: RAC3's own level was not found) |
| No shadow below the charge | It was missed | `blob_shadow_add`'s size and place. Its picture and darkness are approximations, measured in the film |
| The glow after a blast ends too soon and does not reach down | The sparks had no trails (`particle_spawn_glow_us`), and PAL's gravity | Trails, and NTSC-U's gravity: 0.5 / 3600 a tick |

The grey flash is the same in both: 128 is added to the whole picture. It looks greyer over a dark level.

## Differences from RAC3
1. No lock-on by hand and no distance set with L1: RAC2 has neither. The gun picks the enemy ahead by itself, as RAC3's does without a lock.
2. Price and place, RAC2 mode's damage, and the XP a kill gives (times 10) are chosen for RAC2.
3. What a blast reaches goes by bounding spheres. RAC3 asks its collision, in an order that is not known.
4. Each victim is hurt once by a blast and once by a cloud. RAC3 gets to the same by passing over hits that follow too closely.
5. No camera shake, no bending of the whole screen and no light on the surroundings at the Eruptor's blast. The bent light behind a gathering blast is there.
6. The pieces that RAC3 cuts out with a mask are made of small parts, as OpenRAC's renderer keeps no opacity of the picture so far.
7. The wreckage uses RAC2's own piece of debris.
8. The charge leaves from the end of the barrel as worked out from the gun's joints, and starts at a wall that is in between.
9. A charge keeps the upgrade level the gun had when it left.
10. On PAL it all runs with NTSC-U's numbers, at the same speed in seconds.
11. RAC3's special cases for two of its own levels are left out.
12. RAC3 bends a picture that has the dark swirls in it. Here they are drawn over the bent level, unbent.
13. RAC2's sparks shrink as they fade. RAC3's keep their size.

## To look at in RAC2
Whether the mark on the ground is where the charge lands. Where charges leave the barrel, and how the gun sits in the hand. The blast's size and look at V1,
V2 to V4 (acid) and V5, and the frame rate then. Whether anything on the HUD goes missing. Whether 3 to 13 damage feels right in RAC2 mode.
