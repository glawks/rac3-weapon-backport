# Where the Rift Inducer draws (0.20.3)

**Report (glawks, 0.20.2, Todano):** with a black hole open, the HUD and the quick select wheel had no icons and no text.
The fault was in this mod, not in the framework.

## Cause

- OpenRAC notes the place in the game's display list of each thing in a picture (`rac2_anchor`), and `place_commands`
  (`renderer/frame/frame_record.cpp`) puts them back in list order, looking forward only.
- 0.18.0 (V5's bolts) and 0.19.0 to 0.20.2 (the holes too) drew from the mod's frame callback, which runs after the list is finished. The hole's pieces got the place at
  the end of that list, and were kept together with the next picture's HUD. The HUD's places were then not found, and it was left out.
- The log of that session says so many times, for example `70 of 610 commands dropped`, with `EffectQuad` at the list's last tag.
  OpenRAC's own `place_commands`, given that order, drops the same 70 of 610.

## Now

- `src/shared/draw_time.hpp` draws from RAC2's own list of draw callbacks (`gfx_register_world_draw_callback`, NTSC-U `func_0027CDC8`),
  which `RenderFrame` runs after the level and its mobys and before the HUD. RAC2's own lightning and trails are drawn from such lists.
- The list takes addresses of game functions only. The mod gives the address of `Planet_Unlock` with a number no planet has, and its hook
  on that function draws when it sees the number. Every real call goes on to the game.
- It is put on the list after each hero update (hook `Hero_Update`), as the game empties the lists at the start of a tick. While a
  menu lies over the level the list stays as it was, so the holes stay in sight.
- V5's bolts go the same way. They used the same wrong moment.
- The camera moves once between the making of the pieces and their drawing, so the lens's places on the screen follow it.

## Checked, outside the game

- 15 of 15 tests. Stand-in game on `ntsc`, `ntsc2` and `pal`, both balance modes: every piece and bolt is drawn inside the callback, once a
  picture, in menus too. Real planet unlocks still arrive.
- `place_commands` with the new order drops nothing.
- The RY3NO makes the same calls as before.

**Not seen in RAC2 yet.** While Ratchet rides a vehicle or a ship, `Hero_Update` does not run, so holes still open are not seen then.

## In RAC2

glawks's log of 0.20.3 (2026-12-24, NTSC-U, seven levels, framework 0.62.0) and the next one (V4 and V5, Dobbo and Grelbin) have no run of dropped HUD commands in play any more. What is left
are single pictures at level starts, scenes and respawns, where the world itself is among what is dropped.

## Enemy health in RAC2, from the owner's logs

| Level | Class: health |
|---|---|
| Maktar (2) | 2501: 4 |
| Endako (3) | 4083: 1, 4093: 3 |
| Dobbo (9) | 3472: 8, 3343: 12 |
| Joba (11) | 3317: 10, 3318: 10 |
| Todano (12) | 4020: 8 |
| Boldan (13) | 4587: 8, 3747: 18, 3748: 30 |
| Damosel (18) | 2921: 2, 3850: 32 |
| Grelbin (19) | 4304: 32, 3927: 106 |

RAC2 mode's 17/22/25/28/33 takes 10 of these 15 at V1, 11 from V2 on and 14 at V5. Only class 3927 is too strong for
every hole (RAC3 mode's V5 takes up to 100, so for that one too). The numbers stay.
