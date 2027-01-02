# Plasma Whip compatibility assessment

Compares [the analysis](PLASMA_WHIP_BACKPORT_ANALYSIS.md) with framework 0.68.0 (minimum 0.61.0) and this mod at `c70f169` (0.29.0).

**Classes:** 1 directly reusable. 2 adaptable. 4 new engine functionality. 5 recreation required. Nothing needs a framework extension (3).

| Part | Class | How |
|---|---|---|
| Registration, levels, ammo, XP, saves, vendor, HUD, V5's name | 1 | framework service |
| Models, icon, texts, sounds, light, rumble, hits after a pause | 1 | `shared/` |
| Tinted links, holding it as the wrench | 2 | small additions to `shared/shapes.hpp` and `shared/hero.hpp` |
| Rope, throw, waves, whom it strikes | 5 | plain logic in `rope.cpp`, `flight.hpp`, `waves.cpp` and `whip.cpp`, testable without the game |
| Ratchet's swings and slam | 4 | `moves.hpp` calls the game's own `hero_set_move_state` |
| R1 | 4 | OpenRAC's `on_pad`, which only reads here |
| Hiding the handle while it is thrown | 2 | the framework's `set_model_placement`, with a scale of 0.001 |

## Risks
1. **The melee states** are made for the wrench. What else RAC2 does in them with a gun in hand was read, not seen.
2. **R1** may do something of its own in RAC2 in the same moment. Nothing is taken from the game.
3. **His hand's place** decides how the rope swings. It comes from the game's animation, so only the game shows it.
4. **Frame rate** at V5, with up to 900 quads.
5. **Balance.** RAC2 mode's numbers have not been tried in play.
