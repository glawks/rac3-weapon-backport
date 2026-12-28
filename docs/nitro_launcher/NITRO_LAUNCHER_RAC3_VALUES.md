# Nitro Launcher: RAC3's values

NTSC-U (SCUS-97353), read from the owner's own data on 2026-12-25 and from rac3-decomp at `47fb8494` (`src/us/levels/shared`, which wins over PAL's
where the two differ). Units and steps of a sixtieth of a second. Confirmed unless marked.

## 1. Weapon table (0x2C5640, rows 119 to 123)

| | V1 | V2 | V3 | V4 | V5 |
|---|---|---|---|---|---|
| Damage | 10 | 12 | 15 | 20 | 40 |
| XP to leave | 200 | 500 | 1100 | 2600 | |
| Most ammo | 8 | 8 | 10 | 10 | 12 |

0.5 shots a second. A round costs 50, a crate has 1, the gun itself has price 0. Gun classes 6245 (V1 to V4) and 6277 (V5), scales 0.0511215 and
0.0558938. Icon 60084. Names 185 and 2696 to 2699, texts 2759 and 5409 to 5412. Later levels add parts 199920, 199921 and 199922.

## 2. The throw (`nitro_update`, `nitro_v5_update`, `nitro_arc`)
- Target: up to 11.1 away and 22.5 degrees to either side. Score: sideways angle x 3 + up or down x 0.2 x distance + distance x 0.1, the lowest wins.
  Without one: 12 ahead.
- Speed over the ground 12.5 a second, worked out for a gravity of 16 a second a second. A charge itself falls with 12.
- A throw faster than 0.5 a step is set to 0.3667. The Eruptor's is turned by -10 degrees with a target and +5 without.
- 40 steps in first person before the first shot. 23 steps after drawing.
- Mark: pictures 88 (0x70F0F0B0) and 87 (0x50F0F0B0), one turn in 180 steps, opposite ways.

## 3. The charge (`nitro_charge_update`)
- Class 6234, shown a quarter larger than its scale of 0.00789418.
- On the level or a crate it is thrown back off the surface and goes off 10 steps later. On anything else, or within 1.5 of an enemy, at the next step.
- After 40 steps it goes off as soon as ground is within 1 below it.

## 4. The blast

| | V1 to V4 (`nitro_blast_update`) | V5 (`eruptor_blast_update`) |
|---|---|---|
| Gathers | 9 steps | 14 steps |
| Flashes | 2 steps | 3 steps |
| Hurts | 19 steps | 29 steps |
| Reach | 2 to 6 (V4: to 7) | 3 to 11 |

Mask 0x1030000, the gun's damage. RAC3 passes over a hit that comes again within eight ticks, so each victim is hurt once.

## 5. The acid cloud, V2 to V4 (`nitro_acid_cloud_update`)
30 steps, reach 3.5, 3.75 and 4. One bolt a step in any direction, and from V3 on one at each enemy within reach, with a thousandth of the gun's damage and
mask 0x110000. At most 8, 12 and 16 bolts at once.

## 6. The Eruptor's small shots (`enemy_bullet_update`)
15 of them: at up to 10 things between 8 and 13 away, the rest any way round, 20 degrees down to 15 up. 20 to 30 a second, 10 damage, mask 0x10000,
180 steps at most.

## 7. Looks and sounds
- Pictures 11, 14, 16, 23, 26, 29, 42, 43, 47, 54, 57, 61, 63, 71 to 77, 87 and 88 of the effects, 12, 25 and 60 of the particles.
- Sounds: the guns' 0 (shot) and 1 (empty), and the charge's 0 as it goes off. The charge's 1 is there but no code plays it.
- Rumble 0x8C for a count of 5 (V5: 7), and 0xD2 for 10 as the Eruptor bursts.
- Colours, sizes and times of each piece are in `src/weapons/nitro_launcher/looks.cpp` and `effects.cpp`, beside the routine each is from.

## 8. Worked out, not read
- Muzzle: point 0 of each gun, from its joints' resting places: (0.1790, -0.8164, -0.0140) and (0.1806, -0.9932, 0.0053).
- The mesh of the rings on the ground, written as a formula that gives the same 64 pieces.

## 9. Not known
The colour of the light the Eruptor's blast gives off (its reach is 20). The order in which RAC3's collision finds victims. PAL's numbers.
