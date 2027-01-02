# Suck Cannon compatibility assessment

Compares [the analysis](SUCK_CANNON_BACKPORT_ANALYSIS.md) with framework 0.68.0 (minimum 0.61.0) and this mod at `5253990` (0.30.0).

**Classes:** 1 directly reusable. 2 adaptable. 4 new engine functionality. 5 recreation required. Nothing needs a framework extension (3).

| Part | Class | How |
|---|---|---|
| Registration, levels, XP, saves, vendor, HUD, V5's name | 1 | framework service |
| What is inside as ammo | 1 | the framework's `add_ammo` and `shoot` |
| Gun, icon, texts, sounds, target mark, explosions, hits | 1 | `shared/` |
| Taking crates and enemies out of the level | 2 | `shared/game_crates.hpp`, moved there from the Rift Inducer, and `shared/game_enemies.hpp` |
| Pictures | 2 | the room for all weapons' pictures is twice as large now |
| Vortex, reel, shots, button | 5 | plain logic in `vortex.cpp`, `reel.cpp`, `shots.cpp` and `suck_cannon.cpp`, testable without the game |
| The thrown enemy or crate itself | 4 | OpenRAC's `moby_spawn`, moved by the mod |
| Bolts drawn in, bolts from a broken crate | 4 | the game's own data and `moby_spawn_bolt_pickups` |

## Risks
1. **Thrown enemies** are mobys made without their own data. That one of them draws wrongly, or harms the game, can only be seen there.
2. **Which enemies count as small** depends on two limits that were set from few known values.
3. **Room for pictures:** 512 KB at 0x300000 instead of 256. By the function names of OpenRAC's three discs all levels have code from there to beyond 0x3F0000. Each byte is put back at once.
4. **Frame rate** while it sucks, with up to 900 quads.
5. **Balance.** RAC2 mode's numbers have not been tried in play.
