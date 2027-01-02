# Infector: how RAC3 does it

Read from the RAC3 decompilation (reference only) and the owner's own disc data. The Infecto-Bomb is its fifth level, with another gun and other shots.

| What | Where in RAC3 |
|---|---|
| V1 to V4's gun | `infector_update` (NTSC-U `func_L01_003688E8`), `infector_muzzle_offset`, `infector_throw_spray` |
| Their blob | `infector_blob_spawn`, `infector_blob_update` (`func_L01_003DE4F0`), `infector_blob_particles`, `infector_blob_gas` |
| V5's gun | `infector_v5_update` (`func_L01_00389F58`), `infector_v5_marker_draw`, `landing_marker_draw` |
| Its bomb | `infecto_bomb_spawn` (`func_L01_0038EE78`), `infecto_bomb_update` (`func_L01_0038E3A0`) |
| Its burst and the blobs from it | `infecto_burst_start_fx`, `infecto_burst_update`, `infecto_small_blob_spawn`, `infecto_small_blob_update` |
| The infected | `enemy_infection_update` (`func_L01_0044F5E8`), `enemy_find_target` (`func_L01_00456C98`) |

## What it does
1. **V1 to V4** throw one blob at a press. It bounces along, turns to the nearest enemy at each bounce (within 5 units, not infected yet) and bursts on touch.
   It hurts nobody: **an enemy is infected for damage / health × 600 ticks**.
2. An enemy with next to no health (2 or less) is infected by a blob that goes on.
3. **V5** throws a bomb in an arc, while fire is held, to an enemy ahead or 12 units on. Everyone within 5 units of the blast is infected. Five blobs like V1's and
   a small one come out of it.
4. **The infected** look for the nearest enemy that is not infected, on their own level (10 units up or down), and fight it. The hero is no target to them.
5. After 300 ticks an infected enemy loses 0.2% of its most health a tick. It dies with 1 health or less, or when it has found nobody else for 90 to 150 ticks.
   When its time is up it is an ordinary enemy again.
6. Bosses (target modes 2 and 3) are not infected.

## Quirks that are kept
- The time of an infection is the same number of ticks on PAL, so it lasts longer there.
- V5's small blob marks enemies as infected without giving them any time, so it does nothing to them.
- A blob bursts on an enemy that is infected already, and is lost.

## RAC2's enemies
They have no such idea. In the code read, they go for the hero by reading his place, and hurt him through the same routine as everything else (`Moby_PostHit`).
