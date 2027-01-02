# N60 Storm compatibility assessment

Compares [the analysis](N60_STORM_BACKPORT_ANALYSIS.md) with framework 0.68.0 (minimum 0.61.0) and this mod at `40410ea` (0.27.0).

**Classes:** 1 directly reusable. 2 adaptable. 5 recreation required. Nothing needs a framework extension (3) or new engine functionality (4).

| Part | Class | How |
|---|---|---|
| Registration, levels, ammo, XP, saves, vendor, HUD, V5's name | 1 | framework service |
| Aim, target mark, hits, models, icon, texts, sounds, rumble | 1 | `shared/` |
| Lightning, repeated hits, drawing of flat pieces | 2 | taken out of the Shock Blaster into `shared/shock`, `shared/repeat_hits.hpp` and `shared/quad_art.hpp` |
| The gun's two-coloured glow | 2 | `HeldProp` takes three colours now |
| Firing and bullets | 5 | plain logic in `storm.cpp`, testable without the game |

## Risks
1. **Ricochets** need RAC2's collision to answer with the surface's own direction. It does for the Disc Blade Gun's blades.
2. **Frame rate.** Up to 800 quads are drawn at once. It has to be seen.
3. **Balance.** RAC2 mode's numbers have not been tried in play.
