# Nitro Launcher compatibility assessment

Compares [the analysis](NITRO_LAUNCHER_BACKPORT_ANALYSIS.md) with framework 0.68.0 (minimum 0.61.0) and this mod at `f23e877` (0.24.0). Judged from source.

**Classes:** 1 directly reusable. 2 adaptable. 5 recreation required. Nothing needs a framework extension (3) or new engine functionality (4).

| Part | Class | How |
|---|---|---|
| Registration, five levels, ammo, XP, saves, vendor, HUD, V5's name | 1 | framework service |
| Fire while held, empty click, rumble, gun and glow | 1 | as the Annihilator |
| Picking the target, the throw, the landing mark | 5 | its own scoring and arc |
| Charge, blasts, cloud, small shots | 5 | plain logic in the weapon, testable without the game |
| Who is within reach | 2 | `GameWorld::bodies`, by bounding spheres |
| The small shots' explosion | 2 | `shared/blast.hpp` |
| Rings, bands, discs, lens, arcs, rays | 2 | `GameQuads`, drawn from `Weapon::draw()` only. The lens and discs follow the Rift Inducer's |
| RAC3's particle pictures | 2 | `Rac3Level::particle` is new; the effect pictures' reader was there |
| Models, icon, text, sounds | 1 | `shared/rac3_data`, `shared/gltf` |

## Risks
1. **Room for pictures.** All weapons share 256 KB. RAC3's pictures for this one take 102 KB, and with the others there about 50 KB are left. If they do not fit, the
   mod's own small ones are used.
2. **Quads.** A blast has up to 280 (V1) to 950 (V5) pieces of light a picture. The frame rate has to be seen in the game.
3. **Balance.** RAC2 mode's damage has not been tried in play.
