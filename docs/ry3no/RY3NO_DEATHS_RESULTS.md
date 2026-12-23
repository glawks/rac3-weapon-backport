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
| Particles | a flame and its glow for each of its limbs, each tick: `func_L01_00314620` | in the first tenth of a second 5 flakes for each limb, each tick: `func_L01_00315350` |

A flake (`func_L01_00475770`, `func_L01_00475910`) hangs for 1.7 to 2 seconds while it darkens, falls at 1.6 to 6 units a second a second,
lies until 5 seconds after it began to fall, and fades in 2.5. Half of them puff as they land.
A flake is one of three pictures: a ball of spikes, smoke, or a splinter of rock. Bosses that RAC3 marks (`+0xE` of
their record is 3) take the hit as any other.

These numbers are **authentic**, from rac3-decomp and the NTSC-U data.

**Limbs** are the balls and capsules on an enemy's joints that its shadow is cast from (`func_003C2B88`, which has
`func_003D1708` build them): 15 of them for most of the walking enemies of RAC3's first level. A flake or flame is 0.7 to 1 of its limb's radius.

## Corrected in 0.15.1

Up to 0.15.0 this mod took the enemy's **collision** shapes for the limbs. That was wrong: many enemies have only one or a few, as wide as the
whole enemy. The owner's picture of V5 showed what came of it, a few furry balls as large as Ratchet's head and chest. The size of a flake for its shape was right,
and so were its colours.

0.15.1 itself **crashed** in the game at the first kill from V2 on. It asked `moby_transform_joint_point` (`func_0029FC20`) for joints by number, but
that takes the number of an entry in the class's joint list, which has fewer. Since 0.15.2 the joints are posed as RAC2's own `func_0029F6A0` does it, with
`func_002A3110` asked for matrices alone, and the scratchpad it writes is put back.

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
- At most 1200 flakes and 600 flames at once, shared among the enemies, and never more than half of the free flakes to one tick's dead. RAC2 has room for 2048 particles in all, its own among them. RAC3 has no such limits.
- **Assumed:** that RAC2's shadow blocks are laid out as RAC1's and RAC3's are (class bytes +0xF and +0x14). RAC2 reads the same two kinds of record
  from them, and this mod checks every record before it uses any.
- An enemy that casts no shadow has no limbs. RAC3 then burns 16 places on its mesh, small, and makes no dust. Here the places are in its collision shapes,
  an **approximation**, and V5 makes a little dust of it too, in flakes as small as those flames.
- The owner's picture shows RAC2 has the ball of spikes and the smoke. Whether it has the splinter of rock at the same place is not known:
  without one that third of the flakes is smoke. No splinter can be seen in the picture.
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
| 0.15.2: limbs on turned joints and a turned enemy end up where they should, 40 rounds with limbs and 4 without on each disc, an hour of volleys, memory errors | pass, stand-in host |
| How it looks since 0.15.2, XP and bolts, and whether any enemy's own death still shows, in RAC2 | **not tested yet** |
