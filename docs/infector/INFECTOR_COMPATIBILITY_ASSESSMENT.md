# Infector compatibility assessment

Compares [the analysis](INFECTOR_BACKPORT_ANALYSIS.md) with framework 0.68.0 (minimum 0.61.0) and this mod at `0c82255` (0.28.0).

**Classes:** 1 directly reusable. 2 adaptable. 4 new engine functionality. 5 recreation required. Nothing needs a framework extension (3).

| Part | Class | How |
|---|---|---|
| Registration, levels, ammo, XP, saves, vendor, HUD, V5's name | 1 | framework service |
| Aim, models, icon, texts, sounds, rumble, bouncing, landing mark | 1 | `shared/` |
| Smoke lying on the ground, see-through props | 2 | small additions to `shared/quad_art.hpp` and `shared/shapes.hpp` |
| Blobs, bomb, infection | 5 | plain logic in `blobs.cpp` and `infection.cpp`, testable without the game |
| Enemies that fight each other | 4 | `turning.hpp`, with two of OpenRAC's own means for mods: its call around each moby's update, and a hook of `rac2.combat.post_hit` |

## Enemies that fight each other
While the game updates an infected enemy, or a shot it made, the hero's record and moby are moved to where its prey stands. Straight after they are put back byte for byte.
A hit it then gives him goes to the prey instead, as the Infector's, so that its kills count for the Infector.

## Risks
1. **Enemies that act on the hero in another way** than by his place and `Moby_PostHit` will not turn.
2. **Another mod** may already have OpenRAC's call around the updates, of which there is one. Infected enemies then only weaken and die, and the log says so.
3. **Sight.** An enemy that asks for a clear line to the hero may be stopped by the prey's own body.
4. **Frame rate** at V5, with many effects and infected enemies.
5. **Balance.** RAC2 mode's numbers have not been tried in play.
