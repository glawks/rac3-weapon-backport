# Spitting Hydra: how RAC3 does it

Read from the RAC3 decompilation (reference only) and the owner's own disc data. V5 is the Tempest.

| What | Where in RAC3 |
|---|---|
| The gun, its charge, shot and noises | `hydra_update` (NTSC-U `func_L01_0031FB90`) |
| The arcs' ends and shape | `hydra_arc_ends_set`, `hydra_arc_points_update`, `vec_cubic` |
| The strike | `hydra_spit_strike` |
| Drawing, and what an arc hurts where it meets the level | `hydra_arc_strip_draw`, `hydra_marks_draw`, `hydra_fire_draw`, `hydra_charge_draw`, `hydra_muzzle_glows`, `hydra_glare_spawn` |
| The bolt to a near enemy | the lightning moby 0x1195, as the Rift Ripper's |
| How often one attacker can hurt | `moby_hit_damage` |

## What it does
1. **Hold fire.** It charges by 1 a tick up to 150. Every 15 ticks (V1, V2), 12 (V3, V4) or 10 (V5) it takes hold of one more enemy ahead,
   within 32 units and 20 degrees, up to 3, 4, 5, 6 or 7. Each has a green mark. All turn red once it holds as many as it can.
2. **Let go.** Under 20 ticks of charge it fizzles and costs nothing. Else it costs a round and as many arcs leave as it can hold. Those without a
   target go beside the last one that has one, or straight ahead.
3. **Strike**, when 27 ticks of the shot are left: each arc hurts what the line to its end meets, and all within 1 unit (V5: 2).
4. **A bolt** goes to the best enemy or crate within 10 units, 6 ticks later (PAL 5), for half the damage. V5's is the lightning's own, with 3.
5. **V5** also hurts what is near the places where its arcs meet the level, while it charges and while it fires.
6. A shot lasts 30, 30, 35, 35 or 40 ticks. It does not charge meanwhile.

## A quirk that is kept
The game ignores a hit that comes too soon after one by the same attacker (10 ticks on NTSC-U, 8 on PAL). At V3 and V4 the strike comes 8 ticks into
the shot, just after the bolt. So **an enemy within 10 units that the bolt picks takes only half the damage at V3 and V4**. At V1 and V2 the strike is first, and
V5's bolt counts as another attacker.
