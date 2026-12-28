# Rift Inducer and Rift Ripper: source analysis

What RAC3's weapon does, read from the decompiled source on 2026-12-23. Nothing here was run or measured.

- **Commit investigated:** rac3-decomp `081408d818d26819af9724c50ade28f16736ab14` (`master` on git.openrac.dev). The weapon's files are
  identical in `47fb84943843a1c4fea0b561e1eefd39821703c0`, the commit OpenRAC pins.
- RAC2 comparison: rac2-decomp `7546499`, OpenRAC `6058761`.
- Symbols are PAL (50 ticks a second) unless "NTSC-U" is given. Readable names are the decomp project's, not Insomniac's.
- Paths are under `src/levels/shared/`. The NTSC-U update functions are `src/us/levels/func_L01_00372990.c` (gun) and `func_L01_00373990.c` (rift).

## 1. One weapon, five versions

The Rift Inducer is item **0x5F (95)**, and the **Rift Ripper is its V5**: row 99 of the same weapon, reached through `next_row`. The code
branches on `level >= 4`. OpenRAC's `save_edit_rac3.rs` gives the names and ammo caps.

| | V1 | V2 | V3 | V4 | V5 Rift Ripper |
|---|---|---|---|---|---|
| Max ammo | 8 | 8 | 10 | 10 | 12 |
| Held model class | 0x1C67 | 0x1C67 | 0x1C67 | 0x1C67 | 0x186A |
| Extra gun parts (`m+0x7C`) | none | 1 | 3 | 7 | own model |
| Lightning on enemies nearby | no | no | no | no | **yes** |
| Shot, black hole, reach, time open | same | same | same | same | same |

What levels V1 to V4 change is the damage number, which decides **which enemies can be swallowed** (section 3.3).

## 2. Source map

| Part | Function | File |
|---|---|---|
| Held gun | `rift_inducer_update` `func_L01_003739C0` | `L01_00373438.c` |
| Muzzle sparkles, flames, flash | `func_L01_00373F78`, `func_L01_003743C8`, `func_L01_00374630` | `L01_00373438.c`, `L01_003743C8.c`, `L01_00374630.c` |
| Shot spawn (class 0x186B) | `rift_spawn` `func_L01_00374790` | `L01_00374630.c` |
| **Shot and black hole** | `rift_update` `func_L01_003749E8` | `L01_00374630.c` |
| One enemy, one hole | `rift_target_take` `func_L01_00374908` | `L01_00374630.c` |
| The six holes | `func_L01_003778D0`, `func_L01_00377908`, `func_L01_00377940`, `func_L01_003779C8` | `L01_003778D0.c` |
| Pull | `vec_spring` `func_L01_00448340` | |
| Drawing: flight, open, closing | `func_L01_003770A8`, `func_L01_00376490`, `func_L01_00376D08` | `L01_00376178.c` |
| Trail | `func_L01_003773C0` | `L01_003773C0.c` |
| V5's bolts (class 0x1195) | `lightning_bolt_spawn` `func_L01_0034E558`, `func_L01_0034EAA0` | `L01_0034D2F0.c` |

## 3. Behaviour

### 3.1 Firing
- One round a shot, **one shot for each press** (the pad's word at +0x1A4 is "pressed this tick"), at most one every 25 ticks (NTSC-U 30):
  **0.5 s** at every level. Only R1 held in first person repeats. Earlier versions of this text said a held button fires on.
- The shot leaves the way the hero's body faces (in first person or lock-strafe, the way the camera looks) at 60 to 80 units a second, at random.
- Gun sound 1 for the shot and 5 when empty. A rumble pattern, sparkles, two flames and a one-tick flash.
- `gun_target` is called with a 2 to 3 degree cone and 35 range, but its result does not steer the shot.

### 3.2 Flight
- The shot loses 9.6% of its speed a tick (NTSC-U 8%) and sways in a circle around its course.
- It opens after 30 ticks (NTSC-U 36), **0.6 s**, wherever it is. Worked out, that is **11 to 15 units** from the gun.
- If it meets something first, it opens there, half a unit off the surface. The hit it posts has 0 damage.

### 3.3 The black hole
- **Reach:** 9.5 units.
- **What it takes:** an enemy whose health is **at or below the level's damage** (`damage * size * 2`, and size is always 0.5). It takes one at
  a time, and an enemy goes to the nearest hole.
- **What it leaves:** an enemy with more health is **not hurt or moved at all** at V1 to V4.
- **Crates** (classes 500 to 540) are always taken, except the Inferno crate, 504. Each gets a hit of 1 as it is taken, so
  ordinary crates break at once and drop their loot. Only one that stays whole (steel, or an explosive one, then lit) is seen going in. At the
  middle it gets its size back and goes to state 6: put away without loot, never to return.
- **Never taken:** classes 0x1699 (Megabot), 0x16FA (Swamp Monster), 0x165C, 0x1612 and 0x16CB, and whatever is already held still.
- **The pull:** the victim is held still (`+0x34` bit 2), drawn to the middle at up to 5 to 17 units a second (random for each hole),
  spun about all three axes and shrunk 1% a tick for 30 ticks. Up to four linked parts go along and shrink 4.8% a tick.
- **The kill:** within 0.1 units it is marked swallowed (record `+0x2E`), sound 2 plays, a dark puff shows and the XP is added to item 95.
- **Time open:** 10 s (500 ticks, NTSC-U 600). It does not close while it holds a victim.
- **It closes early** when the hero is over 30 units away, or 50 while it holds a victim. Closing takes 0.35 s. A hole told
  to close while it holds a victim nearby opens again.
- **At most six** are open. A seventh closes one of the others.

### 3.4 The Rift Ripper (V5)
As above, and while it is open each enemy within **5 units** has a 1 in 18 chance every tick of being struck by a purple bolt. A bolt deals
**10% of the level's damage** (kind 0x00410000, light push). That is about 2.8 bolts a second for each enemy (NTSC-U 3.3).
So V5 wears strong enemies down until they are weak enough to be swallowed. This is the only way the weapon hurts anything.

### 3.5 Looks
- **Flight:** glowing discs and spirals (effect pictures 75, 76, 71 and 72, glow 11), dark smoke and sparks.
- **Open:** a lens that bends the picture behind it (texture -1, a copy of the frame, through 77), four turning rings (54), 24 rays that grow
  to 1.5 units (18), a white star (57) and glows (11).
- Smoke is drawn into the hole from around it, from the floor under it and from a ring facing the camera.
- **Closing:** the rings and rays shrink to nothing. There is no lens.
- **Sounds of class 0x186B:** 0 loops while open, 2 swallows, 1 closes.

## 4. Open questions

- Answered since by RAC3's data: damage, price, XP, ammo, icon, tuning values and rumble pattern are in
  [RIFT_INDUCER_RAC3_VALUES.md](RIFT_INDUCER_RAC3_VALUES.md), which also corrected the held models in section 1.
- **RAC3's vendor says more than its code does.** Its texts have holes combine from V2 on and reach further at V4. In the code the hole's
  size is 0.5 at every level (`func_L01_003739C0`, NTSC-U `func_L01_00372990`), `rift_update` never changes it, and nothing there joins
  two holes. The backport follows the code.
- Answered in Stage 3: crate state 6 gives the player nothing. RAC2's `CrateUpdate` has the same states.
- The names of classes 0x165C, 0x1612 and 0x16CB, and why 0x1BF5 is swallowed at once.
- Where RAC3 reads the "swallowed" mark was not found. RAC2 does not need it.
