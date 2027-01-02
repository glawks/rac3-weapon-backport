# Plasma Whip: how RAC3 does it

Read from the RAC3 decompilation (reference only) and the owner's own disc data. The Quantum Whip is its fifth level, with the same model.

| What | Where in RAC3 |
|---|---|
| The whip each tick | `plasma_whip_update`, `whip_rope_spawn`, `whip_set_state` |
| Its rope of nine links | `whip_rope_ends`, `whip_rope_lag`, `whip_link_place` |
| Whom it touches | `whip_rope_hit`, `whip_line_hit`, `whip_link_hit_sparks` |
| Its looks | `whip_rope_draw`, `whip_rope_quads_draw`, `whip_strand_draw`, `whip_scorch_draw` |
| V4's and V5's wave after a slam | `whip_shock_wave_spawn`, `whip_shock_wave_update` |
| The throw | `whip_throw` |

## What it does
1. **It is held and used as the wrench.** Fire swings it, up to three times in a row; fire out of a jump slams it down; with R1 held, or in first person, he throws it.
   Each swing, slam and throw takes one round.
2. **The rope** is made of nine links. Each follows the one before with a lag, and the rope stretches from 0.2 a link at rest to 0.9 in a swing.
   In a swing the first two links and the fifth are also turned by the way his hand moves, four, two and one times.
3. **Hits** are looked for along each link, from a swing's 7th tick, a slam's 21st, and all the time while it is thrown. One that is struck is struck again only after
   ten ticks without a touch, so a swing strikes everybody in its way.
4. **Thrown,** the handle itself flies out at 23 units a second, spinning, some eight units far, and comes back. A wall sends it back at once.
5. **From V4** a slam sends a shock wave along the ground: a burst every third tick, each with half the damage within 2 units.
6. **At V5** each swing sends a wave, 4.8 units wide, which flies 20 units at full damage and goes through walls.

## RAC2's side
- `hero_set_move_state` is in RAC2 too, with the same numbers: 0x13 for the three swings, 0x14 for the slam. It is found for every level family and each disc.
- RAC2's state for a throw (0x15) is for the wrench only and ends at once with anything else in hand.
- In an `item_mode` other than 0 those states would throw the wrench itself, so the whip does nothing then.
