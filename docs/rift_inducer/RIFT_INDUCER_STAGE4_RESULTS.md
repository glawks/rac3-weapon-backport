# Rift Inducer Stage 4 results

`rac3-weapons` 0.18.0: at V5, the Rift Ripper, open holes strike enemies nearby with purple bolts that wear strong ones down until
they can be swallowed. V1 to V4 are unchanged. Not run in RAC2 yet. Framework 0.61.0, unchanged.

## Where

| File | What is in it |
|---|---|
| `src/weapons/rift_inducer/bolts.{hpp,cpp}` | who is struck, when, how hard, and the bolts' shape, without engine calls |
| `src/weapons/rift_inducer/bolt_art.hpp` | drawing them with RAC2's own lightning ribbon |
| `src/weapons/rift_inducer/play.hpp` | who can be struck in RAC2, and the hit |
| `src/shared/game_world.hpp` | `aim()`: where a target would be aimed at |
| `src/shared/particles.hpp`, `game_particles.hpp` | `Glint`, a flash that flies off |

## What it does

From RAC3's `func_L01_003749E8` (strikes), `func_L01_0034E558`, `func_L01_0034E808` and `func_L01_0034EAA0` (lightning), and
NTSC-U's `func_L01_00373990`, `func_L01_0034DAA0` and `func_L01_0034DFD0`. Authentic:

- Each enemy within **5 units** of an open hole has a **1 in 18** chance every tick: 3.3 bolts a second for each enemy at 60 ticks, 2.8 at PAL's 50.
- A bolt reaches its enemy in 6 ticks (PAL 5) and then deals **10% of the weapon's damage: 10**. It pushes lightly.
- A hole strikes while it pulls something in too. What is being pulled in is not struck.
- So an enemy of 135 health needs four bolts, and is swallowed at 95.
- The upgrade level now counts, also for holes that are open already.
- **Looks:** two lines, one bowed and one waving, each a white core with a glow of colour 0x800530, purple. Eleven small flashes a tick where it
  hits, until it is over. RAC3 plays no sound of its own for them.

**RAC3's own numbers since 0.20.1** (NTSC-U 0x1DD440 to 0x1DD48C, [read](RIFT_INDUCER_RAC3_CHECK.md) on 2026-12-24): waves, widths, brightness, life and
the texture's speed. RAC2 has the same lightning (moby class 0x1195, `UpdateWaveLineEffect`, `wave_line_draw_ribbon`), so its ribbon draws them. That
takes the widths and the core's colour from RAC2's level data, which has RAC3's for the length of the call and is then put back. 0.18.0 to 0.20.0 used
RAC2's numbers throughout.

## Deviations

1. PAL uses NTSC-U's numbers, with RAC3's own shorter life and faster texture. PAL's were not read.
2. The hit has RAC2's own lightning's mark, 0x810000. RAC3's 0x410000 has a bit RAC2's weapons do not use.
3. When its hole is gone a bolt stays where it was. RAC3's jumps to the hero for its last ticks.
4. Reach goes by bounding spheres, as in Stage 3.
5. At most 32 bolts at once. RAC3 has as many as it has free objects.
6. All bolts share one place of the moving texture.
7. RAC3 also ends a new bolt at a wall in its way, but moves the end to the enemy one tick later. Left out, as it changes nothing.

Corrected on the way: a shot's sway in Stage 2 used the cosine where RAC3 uses the sine. It starts at a random angle, so nothing looks different.

## Checks

| Check | Result |
|---|---|
| Build for Linux and Windows x86-64 | pass |
| All 14 host tests; new: `bolts` (V5 only, open holes only, chance, reach, time to the hit, damage, shape, its end, lost hole or enemy, the limit), at 50 and 60 ticks | pass |
| Stand-in host, 3 discs: at V5 an enemy of 135 health takes four bolts of 10 and is swallowed. Both lines are handed to RAC2's ribbon in the right colour, from the hole to the enemy | pass |
| Same host without RAC2's lightning numbers: one error in the log, bolts still hit, nothing is drawn | pass |
| f7ddde7 and 0.18.0 in the stand-in host, Rift Inducer off, 3 discs, RAC2 mode: the RY3NO makes the same calls, but for looking up more game functions at the start | pass |
| In RAC2 | **not run** |

## To look at in RAC2, at V5

- Purple bolts jump from an open hole to enemies close to it, about three a second for each.
- Enemies too strong at first are swallowed after some bolts.
- The bolts' width and brightness look right, and they end on the enemy.
