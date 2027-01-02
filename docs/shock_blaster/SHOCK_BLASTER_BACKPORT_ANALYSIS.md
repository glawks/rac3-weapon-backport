# Shock Blaster: how RAC3 does it

Read from the RAC3 decompilation (reference only) and the owner's own disc data. V5 is the Shock Cannon.

| What | Where in RAC3 |
|---|---|
| The gun, its charge, shot and noises | `shock_blaster_update` (NTSC-U `func_L01_0036A860`), V5: `shock_cannon_update` |
| A pellet, and its looks | `shock_blaster_ray`, `shock_blaster_ray_end`, `shock_blaster_ray_update`, `shock_blaster_ray_ribbon` |
| The light of a shot | `shock_blaster_shot_draw`, `shock_blaster_charge_rings` |
| V5's rings, domes and beam | `shock_cannon_flash_draw`, `shock_cannon_domes_draw`, `fx_beam_rings` |
| Lightning between enemies | `weapon_shock_mod`, `shock_mod_tick`, `shock_arcs_update`, `shock_arc_draw`, `shock_ribbon_draw` |
| The gun's glow | `hero_hand_item_glow`, item 39 |
| How often one attacker can hurt | `moby_hit_damage` |

## What it does
1. **A shot** costs a round. It hurts what is close around the barrel in full and throws it forward. Then 23 pellets (V5: 26) leave within 17 degrees of
   the aim, 32 units far. Under 10 units a pellet does all of the damage, then three quarters up to 14, half up to 20, and an eighth beyond. An enemy
   takes the strongest hit of a shot, not the sum. Pellets go on through enemies, not through walls.
2. **V1** fires again and again while fire is held, every half second.
3. **V2 to V4** fire on the press. Hold on for 79 ticks (PAL 66), let go, and a charged shot does three times the damage for the same one round.
4. **V5** does the same, but the charged shot is a beam: 40 units, through walls and enemies, ten times the damage, for ten rounds or what is left.
5. **From V4 on** the shock mod comes with it: each enemy hit sends lightning to one other within 8 units, for a quarter of the weapon's damage.

## Quirks that are kept
- The game ignores a hit that comes too soon after one by the same attacker (10 ticks on NTSC-U, 8 on PAL). So the beam hurts each enemy once.
- On PAL a V2 to V4 press that is held gives two shots: the gun is ready again in the very last tick a press waits for it.
- The rings of light narrow again at their end and turn inside out.
