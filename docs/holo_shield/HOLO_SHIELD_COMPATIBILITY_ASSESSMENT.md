# Holo Shield Glove compatibility assessment

Compares [the analysis](HOLO_SHIELD_BACKPORT_ANALYSIS.md) with framework 0.68.0 (minimum 0.61.0) and this mod at `5d85fee` (0.33.0).

**Classes:** 1 directly reusable. 2 adaptable. 3 needs a framework extension. 4 new engine functionality. 5 recreation required.

| Part | Class | How |
|---|---|---|
| Registration, ammo, levels, saves, vendor, HUD, V5's name | 1 | framework service |
| Icon, texts, sounds, pictures, hits, embers | 1 | `shared/` |
| The throw, where it lands, holding a glove | 1 | `shared/landing.hpp`, `Hero::hold_like` |
| V3's and V4's lightning | 1 | `LightningArt`, as the Rift Ripper's |
| Calls around the enemies' updates | 2 | `shared/gate.hpp` now serves several weapons at once |
| The shield's model with a colour and see-through | 2 | `Shapes::show` takes both |
| Giving him health | 2 | `Hero::heal`, as RAC2's own nanotech does it |
| **XP for each hit a shield stops** | 3 | the framework gives XP for kills only. Left out |
| Stopping an enemy's shot | 4 | a hidden moby with a mesh of this mod's own (`barrier.hpp`) |
| Shield, draining, answers, all looks | 5 | plain logic in `shields.cpp` and `looks.cpp`, testable without the game |

## Risks
1. **What counts as an enemy's shot is a rule of this mod**: something that moves, lives not, and did not appear beside Ratchet. A shot this misses flies through the shield.
2. **The hidden moby is a crate or a shot of the game's own** with its update off. Nothing of this kind has been tried in RAC2 before, apart from the Suck Cannon's.
3. **It levels slowly**, above all at V1 and V2, as it hardly kills.
4. **Balance.** RAC2 mode's numbers have not been tried in play.
