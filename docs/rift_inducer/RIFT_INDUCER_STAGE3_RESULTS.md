# Rift Inducer Stage 3 results

`rac3-weapons` 0.17.0: black holes pull in, shrink and swallow enemies and crates. They still look like plain balls and make
no sound. Not run in RAC2 yet. Framework 0.61.0, unchanged.

## Where

| File | What is in it |
|---|---|
| `src/weapons/rift_inducer/rifts.{hpp,cpp}` | catching, the pull, shrinking and swallowing, without engine calls |
| `src/weapons/rift_inducer/play.hpp` | which enemies and crates of RAC2 may be taken, credit for the kill |
| `src/weapons/rift_inducer/crates.hpp` (since 0.31.0 `src/shared/game_crates.hpp`) | RAC2's crates in a hole |
| `src/weapons/rift_inducer/balance*.hpp` | the damage of V1 to V5 |
| `src/shared/game_enemies.hpp` | `seize()`, `poses()` and `put()`: a held enemy that is moved |
| `src/shared/game_world.hpp`, `pose.hpp`, `damage.hpp` | `still()`, `pose()`, `put()`, and which bodies are breakable |

## What it does

From RAC3's `func_L01_003749E8` (NTSC-U `func_L01_00373990`), `func_L01_00374908` and `func_L01_00448340`. All authentic:

- An open hole takes one enemy or crate at a time within 9.5 units, the first in the game's own order.
- **Which enemies:** those with no more health left than the weapon's damage: **50 / 65 / 75 / 85 / 100** for V1 to V5. Stronger ones
  are neither hurt nor moved. RAC2 mode uses RAC3's numbers too until Stage 6 tunes it.
- **The pull** speeds up to 5 to 17 units a second, random for each hole. In the tests 9 units take 0.6 to 1.8 seconds.
- The victim turns 0.1, -0.2 and 0.3 radians a tick, and shrinks 1% a tick for the hole's first 30 ticks of pulling, so a hole's
  later victims do not shrink. A trooper's torso and arms follow and shrink 4.8% a tick (NTSC-U 4%).
- Within 0.1 of the middle it is swallowed. An enemy's bolts and XP come there, and the kill counts for the Rift Inducer.
- A hole does not run out of time while it pulls. It closes when the hero is 50 units from its victim, and opens again for a
  victim it still has.
- **Crates:** the hole gives one a hit of 1 as it takes it. Ordinary crates **break at once and drop their bolts**. Steel and lit
  explosive crates are pulled in and vanish without bolts or explosion, and do not come back. The Inferno crate's class is left alone.

## Deviations

1. Reach goes by bounding spheres, not by RAC3's collision query.
2. RAC2's own rule says which enemies may leave their level: the Sheepinator's. Bosses and scripted enemies it spares are spared here.
   RAC3's own list of classes means nothing in RAC2.
3. A victim is held still in the tick it is caught, a tick earlier than in RAC3. Two holes cannot want the same one, so RAC3's rule
   that the nearest wins never applies.
4. While it is pulled an enemy has no health and no collision, so nothing else can hit it or aim at it.
5. RAC3 hits what it meets or takes with 0 damage. That is left out: the framework would credit a later kill by another weapon to this one.
6. The hit of 1 at a crate goes to breakable things only.
7. Broken crates end RAC2's way and may come back as RAC2's do. As in RAC3, the hole stays busy until the broken crate would have arrived.
8. Crates stacked on a pulled steel or explosive crate are told to fall, as when RAC2 breaks one.
9. Something breakable that neither breaks nor may be moved is tried once by the mod, then left alone. RAC3 swallows it.
10. An enemy its level uses again gets its place, angles and size back after it is swallowed, a few ticks out of sight.
11. The dark puff, the sounds and V5's bolts belong to Stages 4 and 5.

## Checks

| Check | Result |
|---|---|
| Build for Linux and Windows x86-64 | pass |
| All 13 host tests; `rifts` now also covers reach, pull, spin, shrinking, one at a time, victims that vanish, broken crates, and no closing with a victim, at 50 and 60 ticks | pass |
| Stand-in host with made-up enemies and crates, 3 discs: at V1 an enemy of 45 health is swallowed and one of 60 is not; at V2 it is. One its level uses again is restored; one of mode 3 is never taken; an ordinary crate breaks; two stacked steel crates are pulled in and put away | pass |
| f7ddde7 and 0.17.0 in the stand-in host, Rift Inducer off, 3 discs, 2 modes: the RY3NO makes the same calls, but for looking up two more game functions at the start | pass |
| In RAC2 | **not run** |

The stand-in host does not run RAC2's code. That enemies look right as they turn and shrink, and that crates and bolts behave, only the game can show.

## To look at in RAC2

- Weak enemies near a hole are pulled in one after another, spin, shrink and vanish. Bolts and XP come.
- Enemies too strong for the upgrade level walk on unhurt.
- Ordinary crates near a hole burst and drop bolts; steel ones are sucked in.
- Troopers go in whole, with torso and arms.
- Arena waves still end once every enemy is swallowed.
