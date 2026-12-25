# Disc Blade Gun compatibility assessment

Compares [the analysis](DISC_BLADE_BACKPORT_ANALYSIS.md) with framework 0.68.0 (minimum 0.61.0) and this mod at `f2b7e6f` (0.22.0). Judged from source.

**Classes:** 1 directly reusable. 2 adaptable. 5 recreation required. Nothing needs a framework extension (3) or new engine functionality (4).

| Part | Class | How |
|---|---|---|
| Registration, five levels, ammo, XP, saves, vendor, HUD, V5's name | 1 | framework service |
| Fire while held, one round a shot, empty click | 1 | as the RY3NO |
| Picking and marking the target | 1 | `pick_targets`, `Markers` |
| Particles, glows, ribbon | 1 | `Particles`, `GameQuads`: draw from `Weapon::draw()` only |
| Reading RAC3's model, icon, text, pictures and sounds | 1 | `shared/rac3_data`, `shared/gltf` |
| The disc's flight, bounces, claims and splits | 5 | plain logic in the weapon, testable without the game |
| Lines that leave out the enemy a disc is going through | 2 | `GameWorld::shot` leaves out the hero only: one more function there |
| Hitting everything within 1 unit | 2 | `GameWorld::bodies`, by bounding spheres where RAC3 uses collision shapes |
| The end's blast | 2 | RAC3's `explosion_spawn`, which the Annihilator needs too: shared |
| Metal or flesh sound of a hit | 2 | RAC3's record byte 9 is not known in RAC2: the flesh one is used |

## Risks
1. **Bounding spheres.** They are larger than collision shapes. V1 and V2 discs end when they touch something, so only enemies, breakables and what the
   disc really met count there.
2. **Bounces.** They need the wall's normal from RAC2's collision, which the Rift Inducer uses already. How a disc behaves in narrow places has
   to be seen in the game.
3. **Balance.** RAC2 mode's damage has not been tried in play.
4. **Props.** Discs are props: at most about 28 at once, within the mod's own limit of 48.
