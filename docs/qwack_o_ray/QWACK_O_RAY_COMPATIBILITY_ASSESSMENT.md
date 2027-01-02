# Qwack-O-Ray compatibility assessment

Compares [the analysis](QWACK_O_RAY_BACKPORT_ANALYSIS.md) with framework 0.68.0 (minimum 0.61.0) and this mod at `966eadf` (0.34.0).

**Classes:** 1 directly reusable. 2 adaptable. 3 needs a framework extension. 4 new engine functionality. 5 recreation required.

| Part | Class | How |
|---|---|---|
| Registration, levels, saves, vendor, V5's name | 1 | framework service |
| Icon, texts, sounds, pictures, hits, explosions | 1 | `shared/` |
| Taking an enemy out with its XP and bolts | 1 | `shared/game_enemies.hpp`, as the Suck Cannon |
| Eggs that bounce | 1 | `shared/game_bounce.hpp` |
| Speeds that ease | 2 | `shared/approach.hpp`, taken out of the Agents of Doom's walker |
| **A gun without ammo** | 3 | the framework refuses one that has upgrades. It holds one round that is never used |
| Ray, lock, ducks, eggs, bar, all looks | 5 | plain logic, testable without the game |

## Risks
1. **The counter shows 1.** It never changes. A weapon without ammo would need a framework change.
2. **Ducks are models, not creatures of the game.** They walk by lines to the level's collision, and nothing can hit them.
3. **Balance.** RAC2 mode's numbers have not been tried in play. A weapon without ammo that removes any enemy but a boss is strong by nature.
