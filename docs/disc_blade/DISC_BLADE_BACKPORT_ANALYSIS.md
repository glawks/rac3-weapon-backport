# Disc Blade Gun: how RAC3 does it

Source: rac3-decomp at `fa43c1c5`. PAL is `src/levels/shared/weapons/shock_blaster_update.c`. NTSC-U has its own copies in
`src/us/levels/shared/weapons/`: `disc_blade_update.c`, `blade_disc_update.c`, `disc_blade_glance_sparks.c`, `disc_blade_smoke_trail.c`.
At V5 it is the **Multi-Disc Gun**. "Tick" is a game tick: 60 a second on NTSC-U, 50 on PAL.

**Read** means read in the code. **Unread** means the number is in the disc's data, which this thread has not been able to open yet.
**Published** means from a wiki, and is not a read value.

## Functions

| What | PAL | NTSC-U |
|---|---|---|
| Gun, `disc_blade_update` | func_L01_0036FF90 | func_L01_0036EFC0 |
| `blade_disc_spawn` | func_L01_003706F0 | - |
| Disc, `blade_disc_update` | func_L01_00370A48 | func_L01_0036FA78 |
| `disc_blade_glance_sparks` | func_L01_00371CA8 | func_L01_00370CD8 |
| `disc_blade_ribbon_draw` | func_L01_00372128 | - |
| `disc_blade_sprites_draw` | func_L01_00372240 | - |
| `disc_blade_smoke_trail` | func_L01_00372430 | func_L01_00371430 |
| `explosion_spawn` | func_L01_003303B8 | func_L01_0032FE90 |

Item 0x4F (79), weapon table rows 79 to 83. Gun classes 6246 and 7236, disc class 6247 (0x1867).

## The gun (read)
- Fires for as long as the button is held, a disc every half second (25 ticks on PAL, 30 on NTSC-U), one round each. Clicks at a press when empty.
- It marks one target: the best in a cone of 0.785 radians at the gun and 0.532 at the end, 20 units long, 35 from V4 on.
- V1 to V4 throw at 0.35 units a tick. With a target, the way to it is turned up by 60.5 degrees; without one, straight ahead is turned
  up by 22.5 degrees. In first person the disc goes where the camera looks.
- V5 throws at 0.7 units a tick, straight, from its two barrels in turn.
- In first person the target is what is under the crosshair.

## The disc (read)
| | V1 | V2 | V3 | V4 | V5 |
|---|---|---|---|---|---|
| Flies for (ticks, PAL / NTSC-U) | 168 / 201 | same | same | 334 / 401 | same |
| Hits an enemy | ends | ends | goes through | goes through | goes through |
| After a wall | bounces | towards an enemy within 10 | same | same | same |
| After an enemy | - | - | towards another enemy within 10 | same | same, and may split |

- **Homing.** With a target its velocity gets 0.1 towards it each tick, and is set to 0.35 a tick again (V5's too).
- **Fall.** Without one, V1 to V4 in third person fall for their first 32 (PAL) or 38 (NTSC-U) ticks.
- **Going from enemy to enemy** (V3 on). An enemy it turns to is claimed for 500 ticks, and no disc turns to it again meanwhile. All claims
  go when any disc ends. Each disc counts them down, so with several in the air they run out sooner.
- **Splitting** (V5). At each hit, while fewer than 15 V5 discs fly: one in N makes another disc, and (N-1) in N end this one. N is 1, 1, 2, 2, 4, 4...
  with each split.
- **Damage** goes to everything within 1 unit, at each hit. V1 and V2 hurt nobody when they bounce off the level; from V3 on that counts too.
- **The end** is a blast: 1 damage within 0.75 at V1 and V2, none at V3, and half the disc's within 4 from V4 on.
- It ends 81 units from the hero, or 50 when 15 V5 discs fly or it has split 4 times.

## Looks (read, but for the sizes marked)
- The disc model turns 60 degrees a tick, and its plane 2 degrees a tick.
- V1 to V4: six glows on it (textures 57, 49 and 47; two sizes and the turn a tick **unread**), smoke and sparks behind it.
- V2 on: a ribbon one unit wide through its last 6 places, 6 ticks apart (4 and 4 at V5). Textures 8, 29, 60, 60.
- A bounce makes 15 glares (V1, V2), or 10 rays, 4 sparkles and 3 bursts (V3 on).
- The end is `explosion_spawn` with other numbers at each level: orange, blue from V3, red at V5.

## Numbers of the weapon table: unread
| | V1 | V2 | V3 | V4 | V5 | Where from |
|---|---|---|---|---|---|---|
| Damage | 25 | 30 | 70 | 120 | 180 | published "power" 500, 600, 1400, 2400, 3600, divided by 20 |
| Ammo | 25 | 25 | 25 | 25 | 25 | OpenRAC's save editor for RAC3 |

The 20 is checked: it turns the published RY3NO and Rift Inducer figures into the ones read from the disc. Price 175,000 and 10 a round, sold from
Obani Gemini: published ([wiki](https://ratchetandclank.fandom.com/wiki/Up_Your_Arsenal_vendors),
[StrategyWiki](https://strategywiki.org/wiki/Ratchet_%26_Clank:_Up_Your_Arsenal/Weapons)).

## Open questions
1. The weapon table's rows 79 to 83, XP steps and ammo in a crate among them.
2. `disc_blade_muzzle_offset`, both barrel offsets, the sprite sizes, and the ribbon's texture places and blend.
3. The models' scales, movements and extra parts, the sounds' volumes, and whether the gun has a glow.
4. The switch D_L01_001DAFF0, which gives the gun another cone (0.349, 0.175, 50 units). Its meaning is not known, so it is not used.
5. In which order a disc finds the enemies near it: `ball_damage` is not decompiled. Read literally, a disc could turn to the enemy it is
   in. This mod puts that one last.

The first three can be read from the owner's RAC3 data on the laptop.
