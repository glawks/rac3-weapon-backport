# Spitting Hydra compatibility assessment

Compares [the analysis](SPITTING_HYDRA_BACKPORT_ANALYSIS.md) with framework 0.68.0 (minimum 0.61.0) and this mod at `3e523e1` (0.25.5).

**Classes:** 1 directly reusable. 2 adaptable. 5 recreation required. Nothing needs a framework extension (3) or new engine functionality (4).

| Part | Class | How |
|---|---|---|
| Registration, levels, ammo, XP, saves, vendor, HUD, V5's name | 1 | framework service |
| Gun, glow, models, icon, texts, sounds, rumble | 1 | `shared/`, as the Nitro Launcher |
| Fire on release | 1 | the framework's trigger gives `held` every tick |
| Finding targets | 2 | `shared/targeting`; its cone can now differ up and sideways |
| The bolt to a near enemy | 2 | the Rift Ripper's lightning, moved to `shared/lightning` and `shared/lightning_art` |
| Arcs, marks, muzzle light | 2 | `GameQuads`, `GameLight`, `GameParticles` |
| Charge, holding, arcs, strike | 5 | plain logic in `storm.cpp`, testable without the game |

## Risks
1. **Room for pictures.** Five of RAC3's take 25.6 KB of the 50 KB left for all weapons (eight since 0.26.1: 34.8 KB).
2. **Collision.** V5 asks for up to 105 short lines a tick during a shot, as RAC3 does. The frame rate has to be seen.
3. **Balance.** RAC2 mode's numbers have not been tried in play.
