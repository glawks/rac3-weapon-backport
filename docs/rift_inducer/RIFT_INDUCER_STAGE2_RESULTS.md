# Rift Inducer Stage 2 results

`rac3-weapons` 0.16.0: the Rift Inducer fires. Its shot flies as RAC3's does and opens where RAC3's opens, shown as plain
balls. **It hurts nothing yet and makes no sound.** glawks has seen it work in RAC2 (2026-12-23). Framework 0.61.0, unchanged.

## Where

| File | What is in it |
|---|---|
| `src/weapons/rift_inducer/rifts.{hpp,cpp}` | the shots and holes, without engine calls |
| `src/weapons/rift_inducer/rift_inducer.cpp` | the trigger |
| `src/weapons/rift_inducer/play.hpp` | where it leaves the gun, and the balls |
| `src/shared/world.hpp`, `game_world.hpp` | `Contact::normal`, from RAC2's `g_coll_hit_normal` |
| `src/shared/hero.hpp` | `forward()` and `side()`, the hero's own axes |

## What it does

From RAC3's `func_L01_003739C0` (gun), `func_L01_00374790` and `func_L01_003749E8` (rift), and `func_L01_003778D0` to
`func_L01_003779C8` (the six places), with NTSC-U's own numbers from `func_L01_00372990` and `func_L01_00373990`. All authentic:

| | PAL, 50 ticks | NTSC-U, 60 ticks |
|---|---|---|
| Shots | one for each press, one round | the same |
| Wait between shots | 0.5 s | 0.5 s (30 ticks) |
| Speed | 60 to 80 units a second, at random | the same |
| Speed left after a tick | 0.904 | 0.92 |
| Sway | 0.698 radians a tick | 0.582 |
| Opens in the air after | 30 ticks, 0.6 s | 36 ticks, 0.6 s |
| Opens at a surface | half a unit off it | the same |
| Stays open | 501 ticks, 10 s | 601 ticks, 10 s |
| Closes when the hero is | more than 30 units away | the same |
| Closing takes | 18 ticks | 21 ticks |
| Rings' radius | grows 0.03 a tick to 1.5, then shrinks 0.125 a tick. **Corrected in Stage 5:** 0.03 for each of its 24 rays, 0.72 a tick | as first read |

- A seventh hole pushes out one of the first four at random. RAC3 does not reset its clock then, so an old one is gone at
  once, without closing slowly. Kept as it is.
- In the tests shots open 11 to 15 units ahead and up to 4 or 5 units aside.
- A shot that leaves the level's space (2 to 1021 on any axis) opens no hole.

## Deviations

1. RAC3 repeats while R1 is held in first person. The framework tells a weapon only about Circle, so here each shot needs a press.
2. RAC2 has no lock-strafe view, so only first person aims with the camera.
3. The hero must be in a state where RAC2's guns fire, and have the gun drawn. RAC3's gun leaves that to its hero code.
4. With a wall between the gun and its muzzle, the shot starts just short of the wall. RAC3's can start behind it.
5. In first person the shot leaves from beside the camera, as the RY3NO's and RAC2's own do.
6. The way up that the shot sways along is the hero's, not the level's at that point.
7. The firing pose is held for the half second between shots.
8. A hole grows out of sight too. RAC3 grows it only while it is on screen.
9. RAC3's hit of 0 damage on what the shot meets is left to Stage 3.

## Checks

| Check | Result |
|---|---|
| Build for Linux and Windows x86-64 | pass |
| All 13 host tests; new: `rifts` (flight, wall, life, distance, six at most, level's edge, new level) and the trigger (one a press, wait, early press, V5's muzzle, ledge, no ammo), both at 50 and 60 ticks | pass |
| 0.15.3 (f7ddde7) and 0.16.0 in the stand-in host, Rift Inducer off, 3 discs, 2 modes: the RY3NO makes exactly the same calls | pass |
| Same host, Rift Inducer alone, NTSC-U and PAL: fires, opens, gives its props back | pass |
| In RAC2, by glawks: red shot, purple balls | works |

## To look at in RAC2

- A small red ball flies out for each press and becomes a see-through purple ball of radius 1.5, in the air or at a wall.
- It closes after 10 seconds, or when you walk more than 30 units away.
- Seven shots in 10 seconds leave six balls.
- Ammo goes down by one a shot. Enemies are not hurt.
