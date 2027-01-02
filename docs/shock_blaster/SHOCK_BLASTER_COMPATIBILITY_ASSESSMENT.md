# Shock Blaster compatibility assessment

Compares [the analysis](SHOCK_BLASTER_BACKPORT_ANALYSIS.md) with framework 0.68.0 (minimum 0.61.0) and this mod at `7b8f767` (0.26.1).

**Classes:** 1 directly reusable. 2 adaptable. 5 recreation required. Nothing needs a framework extension (3) or new engine functionality (4).

| Part | Class | How |
|---|---|---|
| Registration, levels, ammo, XP, saves, vendor, HUD, V5's name | 1 | framework service |
| Gun, glow, models, icon, texts, sounds, rumble | 1 | `shared/` |
| Hits that throw enemies | 1 | the kind of hit RAC3's own gun posts is also the one RAC2's Blitz Gun posts |
| Pellets, rings, domes, beam, lightning | 2 | `GameQuads`, `GameParticles` |
| Room for its 23 pictures | 2 | `GameQuads` now keeps a picture that several weapons use only once |
| Firing, charge, pellets, beam, shock mod | 5 | plain logic in `blaster.cpp`, testable without the game |

## Risks
1. **Collision.** A shot asks for up to 26 lines in one tick, as RAC3 does.
2. **Frame rate.** A shot draws up to 800 quads. It has to be seen.
3. **Balance.** RAC2 mode's numbers have not been tried in play.
