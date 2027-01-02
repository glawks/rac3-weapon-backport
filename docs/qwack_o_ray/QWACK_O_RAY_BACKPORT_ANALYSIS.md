# Qwack-O-Ray: how RAC3 does it

Read from the RAC3 decompilation (reference only) and the owner's own disc data. The Qwack-O-Blitzer is its fifth level, with a gun of its own.

| What | Where in RAC3 |
|---|---|
| The gun each tick, the lock on an enemy, turning it | `qwack_update` (`src/levels/shared/gameplay/qwack_update.c`) |
| Whom the ray goes to | `qwack_beam_target` (`src/levels/01_veldin/weapons/qwack_beam_target.c`) |
| The ray's shape and sparks | `qwack_beam_reset`, `qwack_beam_update` |
| How the ray looks | `qwack_beam_draw`, `qwack_beam_spiral_draw`, `qwack_beam_pulses_draw`, `qwack_muzzle_glow_draw` |
| The bar | `screen_gauge_draw`, kind 1 |
| V1 to V3's ducks and the eggs | `qwack_duck_update`, `qwack_duck_egg_update` |
| V4's ducks | `qwack_duck_v4_update`, `qwack_duck_v4_egg_lay` |
| V5's duck | `blitzer_duck_update`, `qwack_duck_v5_tick`, `blitzer_duck_particles`, `blitzer_duck_trail`, `qwack_duck_v5_star_draw`, `qwack_duck_v5_explode` |
| How a duck finds an enemy | `target_search_level`, `target_l01_score` |

## What it does
1. **While fire is held a ray shines**, up to 12 units long. It costs nothing: the gun has no ammo. In first person it starts after 40 ticks.
2. **It goes to one enemy**: one within 2.5 units in front of him, else the nearest within 30 degrees of his aim. It stays on that one for at least half a second.
3. **The ray does not hurt.** It counts down from the enemy's health, by the gun's damage a second. At zero the enemy is gone and a duck stands there. Letting go starts the count anew.
4. **V1's ducks** stand about, walk, run from Ratchet, and go in a puff of feathers after 1,400 ticks. **V2 and V3's** also lay eggs. An egg bounces, and blows up at an enemy within 2 units or when its
   6 to 8 seconds are over. V3's eggs burn and turn to enemies as they bounce.
5. **V4's ducks** run at an enemy, laying eggs, and blow up there for a fifth of the damage within 3 units.
6. **V5's first duck burns**, flies beside Ratchet, and attacks enemies within 30 units. After eleven pecks it blows up. While it is out, more enemies become V4's ducks.

At most 12 ducks are out. The code of V1's ducks has a quack and an egg, but asks for a higher level before either.

## RAC2's side
- RAC2's Sheepinator takes an enemy out of the game and leaves a sheep. `shared/game_enemies.hpp` follows it for the Rift Inducer and the Suck Cannon: it holds the enemy, hides it, and ends it with its XP and bolts.
- The Sheepinator leaves bosses alone. This weapon does too.

## Other weapons RAC2 lacks
None are left. RAC3's weapon table sells twenty. RAC2 has five of them: Plasma Coil, Lava Gun, Bouncer, Miniturret Glove and Shield Charger. The other fifteen are in this mod now.
