# Flux Rifle compatibility assessment

Compares [the analysis](FLUX_RIFLE_BACKPORT_ANALYSIS.md) with framework 0.68.0 (minimum 0.61.0) and this mod at `df87298` (0.32.1).

**Classes:** 1 directly reusable. 2 adaptable. 4 new engine functionality. 5 recreation required. Nothing needs a framework extension (3).

| Part | Class | How |
|---|---|---|
| Registration, ammo, levels, XP, saves, vendor, HUD, V5's name | 1 | framework service |
| Icon, texts, sounds, pictures, explosions, hits, rumble | 1 | `shared/` |
| The buttons R1 and R2 | 1 | `Session::buttons`, from the Plasma Whip |
| The rings around V4's and V5's beam | 2 | the Shock Blaster's `fan`, moved to `shared/quad_art.hpp` |
| Knowing that he looks through the scope | 2 | `Hero::through_scope()` |
| A frame over the game, but under the HUD | 2 | `Weapon::draw_under_hud`, with OpenRAC's `on_overlay_phases` |
| Zoom, turn speed, detail of distant things | 4 | `game_scope.hpp`, as RAC2's Pulse Rifle does it |
| Shots, beam, trail, flash | 5 | plain logic in `rifle.cpp`, `scope.hpp` and `looks.cpp`, testable without the game |

## Risks
1. **The scope is the first part of this mod that changes the camera.** It must be put back whenever he stops looking, changes weapon or level, or opens a menu.
2. **The beam is bright** and covers the lower part of the view for about a third of a second.
3. **Without the player's RAC3 data** the Lancer is held, and it stays visible in the scope.
4. **Balance.** RAC2 mode's numbers have not been tried in play.
