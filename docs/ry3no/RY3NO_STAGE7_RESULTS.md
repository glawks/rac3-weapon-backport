# RY3NO Stage 7 results

`rac3-weapons` 0.7.0: at V5 the RY3NO has the RYNOCIRATOR's own attack. Missiles gather above and ahead of the hero.
About a second and a half later every enemy around that point is hit at once. The framework is 0.58.0, unchanged.
The owner ran it in RAC2: it gathers, shows its rays and
kills the enemies around.

## The missiles

Authentic, from `ryno_update`, the V2 missile's spawn `func_L01_003DCAA0` and `ryno_missile_v2_update` (`func_L01_003DD0F8`).

| | V2 to V4 | V5 |
|---|---|---|
| Missiles, speed, start | 16, 40 a second, each up to half a second later | the same |
| Targets and marks | yes | none |
| Spiral | 4 to 10 degrees | 50 to 70 degrees |
| Pull | to the target, within 5 units | to the rally point, all the way |
| Flight | 5 seconds | 2 seconds, then they are gone without a blast |
| Reach of a hit | 4 | 1 |

The rally point is 10 units ahead of the hero's chest (+0xE0), the way he faces, and 3 up.

## The strike

`ryno_sun_spawn` (`func_L01_003DEFE8`) and `ryno_sun_update` (`func_L01_003DF1B0`), in `rynocirator.cpp`.

| | 60 Hz | 50 Hz |
|---|---|---|
| Comes when | the volley's first missile leaves the gun | |
| Unseen | 30 ticks | 25 ticks |
| Rays | 64 ticks | 53 ticks |
| Then hits | up to 32 enemies, once, for V5's damage: 500, or 167 in RAC2 mode | |

- **Who:** enemies with health that were drawn in the last frame, within 60 units of the rally point, all the way round and
  up to 80 degrees above or below. Never crates. Since 0.15.3 also those not drawn: see
  [below](#enemies-out-of-the-picture-0153).
- **Walls:** the rally point must see one of them. Those ranked after that one are hit even behind a wall.
- **Rays:** 24, starting 4 units long and growing 0.06 a tick, each turning 2 degrees a tick, orange. RAC3 has one set of
  them, and any strike puts it out. With the button held, volleys come faster than strikes end, so later strikes often show none.

## Splash from V2 on: corrected to RAC3's

Reading the same code again showed a mistake from Stage 4. The full reach of 4 units is only for **enemies**. Crates and other things are
hit only within 1.25 units, by a blast that goes off when a missile ends near something that is not an enemy, or near nothing
(`func_L01_003DD9C8`). The mod used 4 for everything, which fits the owner's report of crates breaking with no missile on
them. V1 does use 4 for everything, as in RAC3.

## Differences from RAC3

- **Not drawn yet (Stage 8):** the white flash that builds up before the strike, the ray's texture and fading tip, trails,
  explosions, sounds, controller rumble, and the coloured fade in which RAC3's victims vanish. They die RAC2's normal death instead,
  until 0.12.0: [enemy deaths](RY3NO_DEATHS_RESULTS.md).
- The gun and its name are still the RY3NO's stand-ins. The name needs framework change F3, which is not approved.
- The hits use the mask of RAC2's own rockets, as before, and splash finds things by their bounding spheres.
- RAC2 mode's 167 is RAC2-adjusted (Stage 6).

## Enemies out of the picture (0.15.3)

RAC3's strike hits only enemies in the picture: `ryno_sun_update` calls `gun_aim_target` with `s0` set, which skips a moby whose drawn
flag (+0x31) is 0. Up to 0.15.2 this mod did the same. The owner asked for the enemies behind the camera too, so this is a **chosen
difference** from RAC3, in both balance modes.

- Range, angles, the most enemies (32) and the sight rule stay RAC3's. With more than 32, those nearest the middle of the view come first.
- An enemy out of the picture is left out when the level hides it (mode bits 0x81) or has taken its collision away.
- V1 to V4 and the aiming of every level's missiles still take only what is in the picture.
- Checked in a stand-in host on three discs: with nothing drawn, 0.15.2 hits none and 0.15.3 hits the same enemies as with all drawn.
  Not seen in RAC2 yet.

## Checks

| Check | Result |
|---|---|
| Build for Linux and Windows x86-64 | pass |
| Missiles stay about the rally point and end after 2 seconds, at both rates | pass |
| The strike's timing to the tick, its rays, volleys that overlap, and a level load | pass |
| All-round targets, no marks, and the corrected splash | pass |
| The built mod in a stand-in host, three discs: 16 missiles and 24 rays at the point, two enemies hit once each, a crate not | pass, with made-up mobys |
| The built mod with the real framework 0.58.0 in a stand-in host, three discs, both modes | pass: accepted |
| In RAC2: the missiles gather and the rays show, on two levels | pass, by the owner's screenshots |
| In RAC2: enemies around the point | pass: the owner saw two die |
| In RAC2: crates | break only in the missiles' direct line of fire, by the owner's report, as this code does |
| In RAC2: V5's damage in either mode, V2 to V4's splash on crates | **not reported yet** |
