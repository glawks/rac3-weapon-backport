# Annihilator: how RAC3 does it

Source: rac3-decomp at `fa43c1c5`, NTSC-U copies in `src/us/levels/shared/`. At V5 it is the **Decimator**. "Tick" is one of 60 a second.
Everything here was read in the code. Numbers from the disc's data are in [ANNIHILATOR_RAC3_VALUES.md](ANNIHILATOR_RAC3_VALUES.md).

## Functions

| What | PAL | NTSC-U |
|---|---|---|
| Gun, `annihilator_update` (V5's class only calls it) | func_L01_0036E578 | func_L01_0036D5A0 |
| `annihilator_fire` | func_L01_0036F120 | func_L01_0036E150 |
| `annihilator_muzzle`, `annihilator_muzzle_smoke` | func_L01_0036E120, func_L01_0036DEB0 | func_L01_0036D168, func_L01_0036CEF8 |
| Rocket, `annihilator_missile_update` | func_L01_00397E98 | func_L01_00396A20 |
| `annihilator_missile_blast`, `annihilator_missile_trail` | func_L01_00399A50, func_L01_00399B18 | -, func_L01_00398688 |
| `annihilator_missile_draw_callback` | func_L01_00399DE8 | - |
| Mine, `bouncer_bomblet_spawn` | func_L01_0031E788 | func_L01_0031E2D8 |
| Mine, `bouncer_bomblet_update` | func_L01_0031E968 | func_L01_0031E488 |
| Small rocket, `small_missile_spawn`, `small_missile_flight` | func_L01_00344A88, func_L01_00343BD8 | func_L01_003441D0, func_L01_00343330 |

Item 0x3F (63), weapon table rows 63 to 67. Guns 6244 and 6279, rocket 6292, mine 6295, small rocket 2690.

## The gun
- Fires for as long as the button is held: one rocket a shot, one round each, 1.7 a second (36 ticks). Not until its recoil is over, nor for
  28 ticks after he draws it, nor for 40 ticks after he goes into first person. Clicks at a press when empty, and once after the last rocket.
- **Lock.** The best target in a cone (0.314 up or down at the gun, 0.297 at the end, 0.314 sideways, 30 units) for five ticks is locked on to and marked.
  Five ticks of another best one lose it, and so at once do its death, its leaving the picture and states that turn the gun.
  In first person the cone is 0.070 and there is no mark.
- **Way.** Locked: to the target. Else to a crate right in front of the gun. Else the way his body faces. In first person and in states that
  turn the gun: along the barrel or the sight.

## The rocket
Flies straight at 60 units a second and never turns, for 75 units, and no further than that from the hero. It keeps 0.25 above the ground. What it
meets takes the level's damage, and everything within 0.75 of the end takes 6, what it met too. Then:

| | V1 | V2 | V3 | V4 | V5 |
|---|---|---|---|---|---|
| Thrown out at the end | - | 4 mines | 6 mines | 6 heavy mines | 7 small rockets |
| Damage of each | - | 10% | 10% | 10% | 20%, within 1 |

If it runs out of range nothing goes off and nothing is thrown.

## The mine
Bounces and turns, with RAC3's gravity. At each bounce it goes for the nearest enemy within 7 that is in the picture, as fast as before. It is
armed after 70 to 75 ticks. From then on the first enemy or crate within 2 (7 for heavy ones) sets it off, and only that one is hurt. Otherwise it goes off after 4 to 6
seconds and hurts nobody. Some materials end it at once.

## The small rocket
Starts slowly, at 1 to 3 units a second towards the camera's side, and gets faster each tick up to 15 to 20. It takes the nearest enemy within 15 (30 from its 61st tick on)
that no other is after; a claim lasts 200 ticks, and all claims go when any of them ends. It turns to it like a spring while wandering around it.
It passes through everything for its first 16 ticks and lives 5 seconds.

## Looks
- Muzzle: 20 streaks, 20 embers, six ticks of smoke, and a light after the recoil. A steady rumble.
- Rocket: smoke every 0.15 units, blue-grey from V2 on. From its fourth tick on a glow and a band of light through its last four places.
- End: `explosion_spawn` at 0.6, 1 or 1.5 times the size, with four sparkles and three flares more at V2 to V4, and debris and burning pieces at V5.

## Not used, and why
The camera's shake, the ring of bent light and the scorch mark of the blast: RAC2's forms of them were not found or cannot be called by a mod.
