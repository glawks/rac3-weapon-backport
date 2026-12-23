# RY3NO enemy deaths

`rac3-weapons` 0.12.0, with framework 0.61.0 unchanged. In RAC3 enemies the RY3NO kills from V2 on do not die their own death.
Stages 7 and 8 called that a coloured fade and left it out. It is more: V2 to V4 **burn** them away, and V5 turns them to **dust**.
Both work in both balance modes. V1's victims die as before, as in RAC3.

## What RAC3 does

| | V2 to V4 (kind 2) | V5 (kind 4) |
|---|---|---|
| The enemy: `func_L01_00315900`, `func_L01_00314158`, `func_L01_00315800` | stands still, and is gone in 1 second | the same |
| Colour it turns to | red, `0x1515FF` (blue, green, red) | dark blue, `0x8F1010` |
| Opacity | from 96 of 128 to 0 | the same |
| Particles | a flame and its glow for each of its collision shapes, each tick: `func_L01_00314620` | in the first tenth of a second 5 flakes for each shape, each tick: `func_L01_00315350` |

A flake (`func_L01_00475770`, `func_L01_00475910`) hangs for 1.7 to 2 seconds while it darkens, falls at 1.6 to 6 units a second a second,
lies until 5 seconds after it began to fall, and fades in 2.5. Half of them puff as they land. Bosses that RAC3 marks (`+0xE` of
their record is 3) take the hit as any other.

These numbers are **authentic**, from rac3-decomp and the NTSC-U data.

## How it is done in RAC2

- `src/shared/enemy_fades.*` runs the fade, `src/shared/game_enemies.hpp` is RAC2's side of it, and `src/weapons/ry3no/deaths.*` has the flames
  and the dust.
- RAC2 has the same bit to hold a moby still (`+0x34`, 2), and the same colour (`+0x3C`) and opacity (`+0x23`).
- Which enemies may go, and how, is **RAC2's own rule for its Sheepinator** (`sheepinator_find_target`, `sheep_spawn_from_object`): the kill is recorded with
  `SetDeathBits`, then the enemy is deleted, or told to retire when its level uses it again. The same record byte marks the bosses.
- The hit still goes through the framework, so the XP is the weapon's.
- A Megacorp Trooper is up to four mobys in RAC2. They go together.

## Differences from RAC3

- XP and bolts come when the enemy is gone. RAC3 gives the XP of V2 to V4 a second earlier.
- RAC2 has no particle that hangs, falls, lies and fades. Each flake is seven of RAC2's own, one after another, and darkens in four steps.
- At most 900 flakes and 600 flames at once, shared among the enemies. RAC2 has room for 2048 particles in all, its own among them. RAC3 has no such limits.
- Places in a shape are picked by RAC2's `coll_scatter_points_in_shapes`, evenly. RAC3 picks them a little closer to the middle.
- An enemy without collision shapes burns or crumbles from one ball at its middle, an **approximation**. RAC3 takes points on its mesh.
- **Assumed:** that RAC2 has the flakes' three pictures at the same places in its lists. The second is used by RAC2's code. The other two are checked for as far as
  possible, with that one instead.
- Other enemies made of several mobys may leave a part behind. The Sheepinator would too.

## Checks

"Stand-in host" as in [Stage 10](RY3NO_STAGE10_RESULTS.md): it does not show how it looks.

| Check | Result |
|---|---|
| Linux and Windows x86-64 builds, 11 of 11 host tests | pass |
| V2 and V5 on an ordinary enemy, one its level uses again, a marked boss, one with too much health, and a trooper; three discs | pass, stand-in host: each kill counted once, with its item, bolts and XP; the reused one gets its colour and collision back; the boss and the healthy one just take the hit |
| The same 300 times on each disc, about an hour of play, with level loads in the middle | pass |
| Memory errors (address sanitizer), three discs | none |
| One hour of volleys on each disc | pass |
| How it looks, XP and bolts, and whether any enemy's own death still shows, in RAC2 | **not tested yet** |
