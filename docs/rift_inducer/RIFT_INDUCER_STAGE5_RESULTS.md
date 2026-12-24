# Rift Inducer Stage 5 results

`rac3-weapons` 0.19.0: the shot, the black hole and the gun look and sound as RAC3's code has them, in place of the plain balls. What
holes do is unchanged. Not run in RAC2 yet. Framework 0.61.0, unchanged.

## Where

| File | What is in it |
|---|---|
| `src/weapons/rift_inducer/looks.{hpp,cpp}` | the shot, its trail, the hole with its lens, rings, rays and smoke, closing, swallowing and the flash at the muzzle, without engine calls |
| `src/weapons/rift_inducer/pictures.{hpp,cpp}` | which of RAC3's pictures are used, and this mod's own for players without RAC3 |
| `src/weapons/rift_inducer/assets.{hpp,cpp}` | pictures, guns and sounds from the player's own RAC3, each with a fallback |
| `src/weapons/rift_inducer/gun.hpp` | the gun's movements, glow and rumble |
| `src/shared/quads.hpp`, `game_quads.hpp` | pieces of a picture in the level, drawn by RAC2's `draw_world_quad` (`func_00280B90`) |
| `src/shared/effect_picture.hpp`, `rac3_data.{hpp,cpp}` | an effect's picture as the games keep it, and a sound that loops without a seam |
| `src/shared/sounds.hpp`, `particles.hpp`, `game_particles.hpp`, `rumble.hpp`, `session.hpp` | sounds that go on, `Spark`, coloured streaks, and the small motor alone |

## From RAC3's code

Sizes, colours, speeds, counts and lives are RAC3's, with its own turning speeds for PAL and NTSC-U:

| What | RAC3 |
|---|---|
| Shot | `func_L01_003770A8`: four turning spirals, three discs and a glow; a purple light of reach 5 |
| Trail | `func_L01_003773C0` (NTSC-U `func_L01_00376328`): a puff every 0.1, sparks, and three flames turning around it |
| Open hole | `func_L01_00376490` (NTSC-U `func_L01_003753F8`): a lens of 32 wedges, four rings that bend the picture, 24 rays, four glows |
| Smoke | `rift_update`: from all around, and from the ground up to 5 below, with chips of it |
| Swallowing, closing | three flashes and sound 2; `func_L01_00376D08` (NTSC-U `func_L01_00375C70`), with sound 1 only for a hole that makes room for a seventh |
| Muzzle | `func_L01_00374630`, `func_L01_003743C8`, `func_L01_00373F78` (NTSC-U `func_L01_00372F48`): one tick of flame, 24 sparkles, 25 streaks |
| Gun | class 7271 with a part more at V2, V3 and V4, class 6250 at V5; the glow of `func_L01_004E3650` (NTSC-U `func_L01_004DF888`) |
| Sounds | shot, empty click, open hole, swallowing and closing, with the volumes, ranges and pitches in the [values](RIFT_INDUCER_RAC3_VALUES.md) |
| Rumble | the small motor, between 180 and 120 of 255, about eight ticks |

**Without RAC3's data** the effects have the same shapes and movements with this mod's own pictures and sounds, and the Lancer is held.

## How RAC3's pictures get into RAC2

`draw_world_quad` finds a picture by the game's list of this frame's uploads, and OpenRAC copies it while the routine runs. For the length of
that call this mod writes its pictures to 0x300000 to 0x340000, where each disc has its program's code (which OpenRAC runs natively and
does not read there), and a list that names them. Then it puts every byte back.

## Deviations

1. **Masks.** RAC3 cuts the lens, rings and discs out with the frame's own opacity, which OpenRAC's renderer does not keep. Here they are made of
   small pieces whose corners are as see-through as the mask is there.
2. Strong parts of a ring are drawn twice at less than half: RAC2 would otherwise let them hide the rays behind them.
3. RAC3's blend number 3, for one glow, is RAC2's own number 3 (plain light if that needs the frame's opacity).
4. The sprites' base size is RAC2's own table. RAC3's (NTSC-U 0x1D7C90) is not read yet, and rings are **assumed** to have the same.
5. Smoke, sparks and streaks are RAC2's own particles of the same kinds, in RAC2's pictures.
6. V5's glow at the gun uses effect picture 11. RAC3's picks entry 1 of a list that is not read.
7. **Assumed:** the gun's three movements are unfolding, rest and recoil, as the RY3NO's are. The weapon's own code names none.
8. **Assumed:** which part shows at which level (as worked out in the values), and PAL's rumble, a tick shorter.
9. Something is drawn when it is in front of the camera and within 96. RAC3 tests the picture's edges too.
10. The sound of an open hole is a few seconds of RAC3's, repeated without a seam.

**Corrected:** Stage 2 had the hole's radius grow by 0.03 a tick. It is 0.03 for each ray, so the rays are out after three ticks.

## Not in it

RAC3's own lightning numbers, for V5's bolts, are still to be read (Stage 4). Price, planet, icon and menu pictures are Stage 6.

## Checks

| Check | Result |
|---|---|
| Build for Linux and Windows x86-64 | pass |
| All 15 host tests; new: `looks`, and more in `rift_inducer`, `rifts` and `rac3_data` | pass |
| The quads drawn by a small stand-in renderer with this mod's own pictures: shot, hole, bend, closing and flash looked at | as meant |
| Stand-in host, 3 discs, with V1's and V5's shots: a million quads, each with its picture found, none broken; the borrowed memory, the list and its count unchanged after every tick; looping sounds stop; the hole stays in the pause menu | pass |
| 0.18.0's RY3NO and this one's in the stand-in host, Rift Inducer off, 3 discs: the same calls | pass |
| RAC3's real pictures, guns and sounds | **not run**: the owner's computer was not connected, so only made-up files of the same format were read |
| In RAC2 | **not run** |

## To look at in RAC2

- The shot is a glowing purple ball with a trail and a light. The hole bends what is behind it, with red and blue rays and dark smoke going in.
- The gun changes from V1 to V4 and again at V5, unfolds, kicks, and its glow pulses.
- Sounds for the shot, the open hole, swallowing, and the click without ammo. A light rumble at each shot.
- The hole does not vanish or flicker in the pause menu, and six open holes do not slow the game down.
- With RAC3's data switched off or missing: the same effects in simpler pictures.
