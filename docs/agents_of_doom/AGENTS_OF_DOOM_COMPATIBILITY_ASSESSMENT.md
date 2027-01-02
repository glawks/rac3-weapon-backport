# Agents of Doom compatibility assessment

Compares [the analysis](AGENTS_OF_DOOM_BACKPORT_ANALYSIS.md) with framework 0.68.0 (minimum 0.61.0) and this mod at `110bc15` (0.31.0).

**Classes:** 1 directly reusable. 2 adaptable. 4 new engine functionality. 5 recreation required. Nothing needs a framework extension (3).

| Part | Class | How |
|---|---|---|
| Registration, ammo, levels, XP, saves, vendor, HUD, V5's name | 1 | framework service |
| Icon, texts, sounds, pictures, explosions, hits | 1 | `shared/` |
| Landing mark | 1 | `shared/landing.hpp`, from the Infector |
| The agents' models with their movements | 2 | `shared/shapes.hpp` plays a model's movements now |
| Where a movement has the gun, the jets and the head | 2 | `shared/gltf.cpp` reads that from the model (`Model::track`) |
| V2 to V4's comet | 2 | the Suck Cannon's looks, moved to `shared/comet_art.hpp` |
| The glove in the hand | 4 | the Lancer's look, which the framework allows, held by the Bomb Glove's numbers (`Hero::hold_like`) |
| Agents, pods, bullets, rockets, the Dread blast | 5 | plain logic in `agents.cpp`, `walker.cpp` and `shots.cpp`, testable without the game |

## Risks
1. **Walking on real levels.** They find their ground with lines to RAC2's collision. Stairs, slopes, lifts and narrow bridges can only be tried in the game.
2. **The glove:** whether the hand and the arm's swing are right shows only in the game. The Bomb Glove's row itself has not been read yet.
3. **Frame rate** at V4 and V5, with eight agents, each with its eyes and jets, and up to 621 quads.
4. **Balance.** RAC2 mode's numbers have not been tried in play.
