# Suck Cannon: how RAC3 does it

Read from the RAC3 decompilation (reference only) and the owner's own disc data. The Vortex Cannon is its fifth level, with a gun model of its own.

| What | Where in RAC3 |
|---|---|
| The gun each tick | `suck_cannon_update` |
| The vortex | `suck_vortex_update`, `suck_vortex_release`, `suck_vortex_fade`, `suck_vortex_tube_draw`, `suck_arc_draw` |
| What it takes | `suck_crate_grab`, `suck_cannon_reel_in`, `suck_cannon_collect_bolt_coins` |
| What it holds | `suck_held_take`, `suck_held_count` |
| V1's to V4's shots | `suck_shot_spawn`, `suck_cannon_shot_update`, `suck_shot_trail`, `suck_shot_ricochet` |
| V5's shots | `agent_comet_spawn`, `agent_comet_update`, `comet_end_fx` |
| The flash at its mouth | `suck_take_in_sparkles`, `particle_sparkle_update`, `particle_burst_update` |

## What it does
1. **Holding fire sucks.** A vortex of ten rings grows from the mouth, one ring every eight ticks, and bends after the gun as Ratchet turns. A wall cuts it off.
2. **After a third of a second** it looks every fourth tick for one thing to take, at four places along the vortex, the near end first. Bolts in the vortex fly to him.
3. **Small enemies and crates** are drawn to the mouth, turning and shrinking. Each kind of enemy says itself whether it may be taken.
4. **What went in is the ammo.** It holds 10 things at V1 and 20 at V4. It has no other ammo, and there is none to buy.
5. **Once fire is let go** with something inside, each press shoots one, the first one in first, every half second while fire is held. When it is empty it sucks again.
6. **Shots** fly 40 units a second and bend a little to an enemy ahead. Crates break on the first thing they meet and leave up to two bolts. Enemies come off walls from
   V2 on and blow up on whatever can be hurt.
7. **At V5** every shot is a comet, whose blast reaches 3 units with full damage.

## RAC2's side
- Crates can be held and put away as the Rift Inducer does it, and enemies through the same code as that weapon's.
- RAC2's enemies have no mark for "small". Their health and size are used instead, see [the values](SUCK_CANNON_RAC3_VALUES.md).
- A bolt on the ground flies to Ratchet by itself once the byte `activated` of its data is set (`UpdateBoltPickupMoby`).
- `moby_spawn_bolt_pickups` leaves bolts, as the game's own crates do.
- OpenRAC's `moby_spawn` makes a moby of any class the level has loaded, so what flies can be shown by its own model.
