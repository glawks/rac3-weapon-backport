# Rift Inducer compatibility assessment

Compares [the analysis](RIFT_INDUCER_BACKPORT_ANALYSIS.md) with framework 0.61.0 (`79c2557`, not merged) and this mod at `fcfb3f4` (0.14.0).
Judged from source: nothing has been built or tried.

**Classes:** 1 directly reusable. 2 adaptable. 3 framework extension. 4 new engine functionality. 5 recreation required.

| Part | Class | How |
|---|---|---|
| Registration, five levels, ammo caps, XP, saves | 1 | framework service |
| Rift Ripper's name, model and picture at V5 | 1 | the framework's per-level fields (0.59.0 to 0.61.0) |
| Vendor, crate ammo, HUD, quick select | 1 | descriptor fields |
| Fire rate, one round a shot, empty click, rumble | 1 | same pattern as the RY3NO; `shared/rumble.hpp`, `shared/sounds.hpp` |
| Reading RAC3's model, icon, text and sounds | 1 | `shared/rac3_data`, `shared/gltf`, `shared/picture` |
| Line hits, enemies, crates | 1 | `GameWorld` |
| "Health at or below the damage" | 1 | `GameEnemies::doomed` asks exactly this, with RAC2's own rule for bosses |
| Taking an enemy out, with bolts and XP | 2 | `GameEnemies::hold` and `finish`, built for the RY3NO's deaths |
| Pulling, spinning and shrinking the victim | 2 | new, small: write place, turn and scale while it is held |
| The shot's flight | 5 | its own short simulation; `shared/missiles` flies differently |
| The hole's rules | 5 | plain logic in the weapon, testable without the game |
| Swallowing crates | 2 | to be tried: how a RAC2 crate should end so that it still gives its contents |
| V5's bolts | 2 | see below |
| Rings, rays, glows, smoke | 2 | `Particles`, `RayProps` and blended props |
| **The lens** | 4 | see below: the one real unknown |
| Framework changes needed | - | **none** |

## The lens
RAC3 bends the picture behind the hole. Three ways, best first:

1. **RAC2's own calls.** RAC2 can draw a copy of the frame too (`GetEffectTextureDescriptor(-1)`, used in `L08_0042E678-g8.c`), and OpenRAC draws
   that for RAC2 (`frame_copy_texture` in `port/game/rac2/profile.cpp`). Whether a mod can make such a call at the right moment is unproven.
2. **The SDK's `haze_set`.** It wobbles the picture inside a ball. It bends, but not inwards: a remake.
3. **No lens**, only rings, rays and glows.

This differs from the RY3NO's screen zoom, which was not built: that one covers the whole screen, and this is a small patch in the world.

## V5's bolts
RAC2 has the same lightning moby, class 0x1195 (`lightning_arc_spawn`, `func_L00_00412FF8`). Its update always starts the bolt at the hero, so it
cannot start at the hole as it is. The bolt's shape can be worked out as RAC3 does and drawn with blended props. The hit is an ordinary
`post_hit_ex` with RAC3's kind, which RAC2 has to be seen to accept.

## Shared code this touches
- `src/mod.cpp`: its `Play` class is written for the RY3NO alone and must be split so that each weapon has its own part.
- `src/shared/game_enemies.hpp`: moving a held enemy.
- `CMakeLists.txt`, `openrac-mod.json`, `README.md`: a second weapon, its settings and the version.

The RY3NO thread edits the same files. It has agreed to stay out of `src/mod.cpp` during the split, once told.

## Risks
1. **Enemies whose level waits for them.** A swallowed enemy must count as killed. The route is the Sheepinator's, which the RY3NO already uses,
   but that has not been seen in RAC2 yet.
2. **Balance.** Everything hangs on one number. Too low and the weapon does nothing, too high and it deletes everything.
3. **The lens**, as above.
4. **Enemies of several mobys.** Only the Megacorp Trooper's parts are known. Others may leave a part behind.
