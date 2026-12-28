# Annihilator compatibility assessment

Compares [the analysis](ANNIHILATOR_BACKPORT_ANALYSIS.md) with framework 0.68.0 (minimum 0.61.0) and this mod at `431780d` (0.23.0). Judged from source.

**Classes:** 1 directly reusable. 2 adaptable. 5 recreation required. Nothing needs a framework extension (3) or new engine functionality (4).

| Part | Class | How |
|---|---|---|
| Registration, five levels, ammo, XP, saves, vendor, HUD, V5's name | 1 | framework service |
| Fire while held, empty click, rumble, muzzle light, gun and glow | 1 | as the RY3NO |
| Picking and marking the target | 2 | `pick_targets`, `Markers`; the five-tick lock is new |
| The rocket, the mines' behaviour, the small rockets | 5 | plain logic in the weapon, testable without the game |
| The mines' bounce | 2 | RAC2's `CollideSweptSphere`: `shared/game_bounce.hpp` |
| The blast (`explosion_spawn`) | 2 | `shared/blast.hpp`, which the Disc Blade Gun uses too |
| Glow and band of light | 2 | `shared/glow_quads.hpp`, drawn with `GameQuads` from `Weapon::draw()` only |
| Who is near a mine or a blast | 2 | `GameWorld::bodies`, by bounding spheres where RAC3 asks its collision |
| Reading RAC3's models, icon, text, pictures and sounds | 1 | `shared/rac3_data`, `shared/gltf` |

## Risks
1. **The bounce.** `CollideSweptSphere` has only been tried through a stand-in. If it does not answer as expected the mines fall through or hang.
2. **Props.** OpenRAC has 256 for all mods. Mines and small rockets are held to 40 each.
3. **Quads at V5.** Each small rocket has 11 pieces of light. With 40 in the air that is about 450 a picture. The frame rate has to be seen in the game.
4. **Balance.** RAC2 mode's damage has not been tried in play.
