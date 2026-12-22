# RY3NO Stage 3 results

`rac3-weapons` 0.3.0: the hero holds his firing pose while the button is down, and each shot launches 8 missiles at V1 or
16 from V2. They hit nothing, do no damage, seek nothing and fly through walls: those are Stages 4 and 5. The framework
is 0.58.0, unchanged. The owner has run it in RAC2
and says it looks good, with a screenshot of a V2 volley in flight.

## Firing pose

| Fact | Source |
|---|---|
| RAC2's guns call `start_equipped_item_animation` at each shot. All 27 levels have a copy, and OpenRAC knows it by name on each disc | rac2-decomp `func_L00_002AF568`, `config/*/levels/functions.tsv`; OpenRAC `release_names.json` |
| The game counts the ticks a pose has been up in hero +0x1D8, while +0x22B8 is on | `hero_l00_update_timers` |
| The Lancer, whose look the RY3NO borrows, ends a pose of 10 ticks or more when it sees no fire button. The framework hides the button from it | `lancer_update` |

- At each shot the mod calls the game's function, as RAC2's RYNO II does.
- While the button is down and the hero may fire, the mod keeps the count at 8, so the Lancer leaves the pose up. This is
  the only thing it writes to the game's memory.
- When the button is let go, the count runs on and the Lancer ends the pose by itself.
- **Assumption:** the borrowed gun is the Lancer. The gun's own model does not change that, but another look would need
  another check.
- PAL's name for the function has two spellings in OpenRAC's tables. The mod tries both, and logs an error if neither is
  there. The weapon then fires without the pose.

## Missiles

| | V1 | V2 to V4 | Source |
|---|---|---|---|
| Missiles a volley | 8 | 16 | authentic, `ryno_update` |
| Speed, units a second | 50 | 40 | authentic, shot speed 50, times 0.8 from V2 |
| Lean from the course | 4 to 10 degrees | the same | authentic, `func_L01_00383FB8`, `func_L01_003DCAA0` |
| Corkscrew, degrees a second, either way round | 360 to 600 | the same | authentic, 6 to 10 a tick at 60 a second |
| Wait at the gun before leaving | none | up to 0.5 s each | authentic |
| Ends after | 5 s, 60 units from the hero, or the edge of the level's space | the same | authentic |
| Leaves from | (0.513, -1.0, 0.183) in the gun's axes | the same | authentic for V1, and the RYNO II has the same point. RAC3's V2 and later leave from the gun's own place, Ratchet's hand; changed at the owner's request in 0.10.0 |

- **Aim:** along the hero's aim, or the gun's barrel in the states that turn it by themselves. In first person, from just
  below and right of the camera. RAC3 and the RYNO II do the same.
  (It did not run before 0.5.1: see [Stage 5](RY3NO_STAGE5_RESULTS.md).)
- **V5 was a stand-in** until [Stage 7](RY3NO_STAGE7_RESULTS.md): it fired V4's volley.
- **Look:** our own plain orange dart. RAC3's missile models, glow and trails come later.
- `src/shared/missiles.*` has the flight and `missile_props.hpp` the drawing. Neither knows about the RY3NO.

## Differences from RAC3

- RAC3 keeps missiles 0.3 above the ground, starts them at a wall between the hero and the muzzle, and stops the first
  person aim at the first wall. All three need line tests, so they come with Stage 4.
- The muzzle point belongs to the RY3NO's model. With the Lancer's look the missiles leave a little to its right.
- A PAL RAC3 turns its corkscrew more slowly (the same degrees a tick, at 50 a second). The mod uses the 60 a second game's
  speed on every disc.
- A missile that waits while the gun is put away leaves from where the gun last was.

## Checks

| Check | Result |
|---|---|
| Build for Linux and Windows x86-64 | pass |
| 8 or 16 missiles and one new pose for each round, and none without, at 50 and 60 ticks a second, all levels, both modes | pass |
| The pose is held only while the button is down and the hero may fire, and the count is changed only while a pose is up | pass, with made-up memory |
| Lean, corkscrew width, speed, both directions, life, range, the level's edge, waiting missiles following the gun | pass |
| Muzzle and aim from the hero's and gun's fields | pass, with made-up memory |
| The built mod in a stand-in host on all three discs: props reused (26 at most for a held V5), frozen in a menu, dropped at a level load, no props to be had, first person | pass |
| Registers with the real framework 0.58.0 in a stand-in host | pass (PAL, RAC3 mode) |
| In RAC2: a V2 volley is seen flying as a cluster of small orange darts | pass, by the owner's screenshot |
| In RAC2: the pose, first person and ledges | the owner says "looks good" about the whole build, **not reported one by one** |
| In RAC2: PAL and the other NTSC-U disc | **not run** |
