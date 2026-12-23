# RY3NO Stage 4 results

`rac3-weapons` 0.4.0: missiles stop at walls and enemies, keep above the ground, and do direct and splash damage. The hits
are posted through the framework, which gives the RY3NO the XP of its kills. They seek nothing yet (Stage 5), and they
end without an explosion to see. The framework is 0.58.0, unchanged. The owner has
run it in RAC2, in RAC3 mode at V1.

## What a missile meets

| | Value | Source |
|---|---|---|
| Each tick: a line down 0.3 from the missile, which rises to 0.3 above any ground found | the same in V1 and V2 on | authentic, `ryno_missile_update` (`func_L01_00384518`). RAC2's RYNO II rocket does it too |
| Then a line from its last place to its new one. It ends on a moby other than the hero and his gun, or on a face of the level with a surface over 0 | the same | authentic, as above |
| A wall between the gun and its muzzle ends the missile there | started 0.05 short of the wall, so its first tick ends it | approximation of RAC3's test at launch |
| First person: aims at the first thing in the middle of the view, up to 30 ahead | | authentic |

The lines go through RAC2's own `CollLine`: `func_002761F8` (`ntsc`), `func_00276098` (`pal`), `func_00276208` (`ntsc2`).
Its result is read from 0x1BAF80, or 0x1BAF00 on `ntsc2`, moved by OpenRAC to where the level has it. If the place found
there is not on the line, the mod logs one error and ends the missile at the end of that tick's line.

## Damage

| | V1 | V2 | V3 | V4 | V5 | Source |
|---|---|---|---|---|---|---|
| Direct hit | 300 | none | none | none | none | authentic, +0x6C |
| Splash, on everything in reach | 30 | 350 | 400 | 450 | 500 | authentic, +0x70 at V1, +0x6C after (`func_L01_003DDDA8`) |
| Reach | 4 | 4 | 4 | 4 | 1 | authentic. From V2 on only to enemies, and 1.25 to the rest: corrected in [Stage 7](RY3NO_STAGE7_RESULTS.md) |

- **RAC2 mode has the same numbers for now.** They are not tuned: RAC2's enemies have their own health. At the first level
  load the mod logs the damage of RAC2's own RYNO II, to compare with in Stage 6.
- The game keeps one hit a moby a tick, the strongest. Missiles that land on one enemy in the same tick do not add up.
- **Kind of hit:** the masks of RAC2's own homing rockets, 0x830000 direct and 0x810000 splash, in place of RAC3's
  0x1030000 and 0x1010000 or 0x110000. Taken from its code. What each enemy and crate makes of them is to be seen in game.
- **Kills:** posted with `post_hit_ex` and the RY3NO's handle, so a missile that lands after a weapon switch still pays
  the RY3NO. With nothing in his hands the hit is the hero's own: it lands, but may give no XP.

## Differences from RAC3

- RAC3 asks its collision for the mobys in a sphere. This takes the live, visible mobys with a collision mesh whose
  bounding sphere is in reach, so splash reaches slightly further around large ones.
- Splash passes through walls, as in RAC3.
- RAC3 throws victims 4 out and 6 up. OpenRAC passes on only the direction, so the shove has the game's own strength.
- From V2 on, RAC3 fades out the enemies it kills. Here they die as RAC2 has them die, until 0.12.0: [enemy deaths](RY3NO_DEATHS_RESULTS.md).
- The hero never takes his own splash.

## Checks

| Check | Result |
|---|---|
| Build for Linux and Windows x86-64 | pass |
| Missiles end once on a wall, carry their damage, and keep 0.3 above a floor, at both tick rates | pass |
| Who is hit, how much and which way, by direct hit and splash | pass |
| Each level's damage and reach, in both modes | pass |
| The built mod in a stand-in host on all three discs: hits on walls and enemies, dead mobys and far ones left alone, his own gun passed through, empty hands, a wall at the muzzle | pass, with a made-up `CollLine` and moby list |
| Registers with the real framework 0.58.0 in a stand-in host, on all three discs | pass |
| In RAC2, V1 in RAC3 mode: missiles hit and kill enemies, break crates, and end on lamps and other structures | pass, by the owner |
| In RAC2: missiles end on raised ground, and those that miss it fly on | pass, by the owner |
| In RAC2: they stop at walls | the owner thinks so |
| In RAC2: a kill's XP goes to the RY3NO | pass, by the owner's log: 62 units for each of two kills |
| In RAC2: V5 in RAC2 mode, whose damage is all splash | the owner saw it break crates that no missile visibly met (see [Stage 5](RY3NO_STAGE5_RESULTS.md)) |
| In RAC2: PAL and the other NTSC-U disc | **not run** |

## For Stage 6

RAC3 mode needs 640,000 of the framework's units for V2. At the 62 units a kill seen here that is about 10,000 kills, so
the XP bar does not visibly move.
