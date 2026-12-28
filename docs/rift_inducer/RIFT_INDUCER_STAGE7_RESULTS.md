# Rift Inducer Stage 7 results

`rac3-weapons` 0.21.0, with framework 0.61.0 unchanged.

## Changed

- **The mod keeps out of other mods' way.** Its drawing goes through `Planet_Unlock` with a number no planet has
  (`src/shared/draw_time.hpp`), and another mod's hook on that function can see that number. 0.20.3 sent it every tick. Now it is sent only
  while a hole, a shot, a bolt or a glow is there to draw. Nothing else needed a fix.

## Checks

"Stand-in host" means the built mod run outside the game, with made-up memory and stand-ins for the game's routines. It shows that nothing breaks and what
is asked of the game, not how it looks or feels.

| Check | Result |
|---|---|
| The game functions the mod asks for by three names, against OpenRAC's `release_names.json` for each disc | all 21 right |
| Its data addresses, against the same file | right where the file has the name; the PAL places of the upload list, the hit result and the upload records have no entry there |
| All three discs, both balance modes | pass, stand-in host |
| Long session, both weapons in turn: about 58 minutes of play in three runs of 0.21.0, one a disc, 3,337 shots, a new level every 100 seconds, menus and scenes | pass: memory does not grow, every light and looping sound is given back, at most 96 of OpenRAC's 256 props |
| Memory errors (address and undefined behaviour sanitizers), all tests, and a shorter session on PAL with 0.21.0 and on all three discs with 0.20.3 | none |
| The RY3NO with the Rift Inducer switched off | the same calls as before Stage 7 |
| Either weapon switched off, or both | pass: not added, progress kept, the log says so |
| Both weapons in one save, and a save read with only one of them | pass, the framework's own registry, 0.61.0 and 0.61.2 |
| No framework | the mod adds nothing and says why in the log |
| An older framework | OpenRAC refuses the mod by its `requires` |
| No RAC3 data | pass, stand-in host: own looks, icon and sounds |
| Beside Acid Lobber 0.19.0, godmode 0.2.2 and framework 0.62.0; saves read back | works in RAC2 (the owner's logs of 0.20.3, NTSC-U) |

## Not checked in the game

- 0.21.0 itself.
- PAL and the other NTSC-U disc: never run in RAC2.
- Play without RAC3's data. The mod's own pictures take about 1,900 pieces a hole, RAC3's about 540, so many holes at once cost more there.
- A real long session, and a mod that hooks `Planet_Unlock` itself. One that does not pass unknown numbers on would hide the holes.
- While Ratchet rides a vehicle or a ship, holes still open are not seen.
