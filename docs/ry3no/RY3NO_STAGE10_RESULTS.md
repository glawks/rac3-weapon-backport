# RY3NO Stage 10 results

`rac3-weapons` 0.11.0, with framework 0.61.0. The framework is **not released**: commit 79c2557 on its branch `claude/project-thread-hcpq3o`.

## Changes

- **A picture for each level.** The Weapons screen shows the gun of the weapon's level, drawn from RAC3's models as V1's was. Framework 0.61.0
  adds `level_menu_picture`. It reads each picture the first time it is shown, because fitting one takes about a third of a second.
- **Fixed: too many props.** OpenRAC has 256 props for all mods together, the framework's guns in hand among them. The mod never gave back the
  ones it was done with. In the long session check it asked for up to 299 in one level, so a gun could have gone unseen. Now it gives idle ones
  back, and takes at most 48 of each mesh, which is three volleys of 16. Any further missile still flies and hits, but is not drawn. The most in
  the same check is now 200.

## Checks

"Stand-in host" means the built mod run outside the game, with made-up memory and stand-ins for the game's routines. It shows that nothing breaks and what
is asked of the game, not how it looks or feels.

| Check | Result |
|---|---|
| NTSC-U, PAL and the other NTSC-U disc, each in both modes, with RAC3's data, with the real framework | pass, stand-in host |
| The same three discs firing at every kind of target; NTSC-U also without RAC3's data | pass, stand-in host |
| Memory errors (address sanitizer), three discs | none |
| Long session: 4 hours of play time on each disc, about 7,500 volleys, a new level every 10 minutes, levels and weapons changing | pass: memory does not grow, every light and prop is given back |
| Pinned and newest framework | the same one, 0.61.0: pass |
| An older framework | OpenRAC refuses the mod by its `requires`. Forced onto 0.58.0 it still registers |
| No framework, or one with another service version | the mod adds nothing and says why in the log |
| An older mod (0.8.0) on framework 0.61.0 | pass |
| Beside the Blaster, in either load order: a stand-in with the Blaster's own description and header | pass: both registered. **Not** the Blaster itself, which only runs on Windows |
| Beside another mod's weapon: ammo, XP and saves apart, with either mod away for a session | pass, the framework's own registry |
| Saves without the mod, then with it again | works in RAC2 (the owner, Stage 1), and in the host test |
| Switched off in the settings | pass: not added, progress kept |

## Not checked in the game

- PAL and the other NTSC-U disc: never run in RAC2.
- The Blaster installed beside it, a real long session, and play without RAC3's data.
- The pictures of V2 to V5 on the Weapons screen.
