# N60 Storm: how RAC3 does it

Read from the RAC3 decompilation (reference only) and the owner's own disc data. The N60 Storm is the weapon; the N90 Hurricane is its fifth level, with
another gun and other bullets.

| What | Where in RAC3 |
|---|---|
| V1 to V4's gun, aim and firing | `n60_update` (NTSC-U `func_L01_003A5928`) |
| Their bullets | `n60_bullet_spawn`, `n60_bullet_update` (`func_L01_0035B390`) |
| Their looks | `n60_bullet_draw`, `n60_bullet_tracer`, `n60_bullet_ember_trail`, `n60_bullet_glance`, `n60_muzzle_draw`, `n60_muzzle_flames` |
| V5's gun | `n90_update` (`func_L01_00322E68`) |
| Its bullets | `n90_bullet_spawn` (`func_L01_00384068`), `n90_bullet_update` (`func_L01_00384338`) |
| Their looks | `n90_bullet_tail_record`, `n90_bullet_tail_draw`, `n90_bullet_impact`, `n90_bullet_fizzle`, `n90_muzzle_draw`, `n90_muzzle_flash_draw` |
| Lightning from V4 on | `weapon_shock_mod`, `shock_mod_tick`, `shock_arcs_update` |
| The gun's glow | `hero_hand_item_glow`, item 47 |

## What it does
1. **Fires while held**, a round a shot, from one barrel and then the other. It points at the best enemy within 35 units of a narrow cone, never at crates, and marks it.
2. **V1's** bullets end on the first thing they meet, and hurt what is within 1 unit of an enemy or 0.6 of a wall.
3. **V2 to V4's** bullets bounce off walls and anything that is no enemy or crate, without a limit, until their time is up.
4. **From V4 on** the shock mod comes with it: an enemy that is hit sends lightning to one other within 8 units, for a quarter of the damage.
5. **V5's** bullets turn to the enemy they were fired at in every tick, and bounce up to 8 times. They go off everything but enemies and crates of class 502, and hurt the
   other things they bounce off.

## Quirks that are kept
- V1 to V4 fire at once at every new press, so quick presses beat holding. V5 must come to rest from its last shot first.
- V5's bullet is not put back to the surface it bounced off. With an enemy behind a thin wall it turns to that one again and can go on through.
- V5 hits closer together than 10 ticks (PAL 8) on the same enemy count once, as the game ignores a repeated hit by the same gun.
