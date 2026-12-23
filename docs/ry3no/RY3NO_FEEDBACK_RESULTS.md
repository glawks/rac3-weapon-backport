# RY3NO: controller rumble and the empty click

`rac3-weapons` 0.14.0, with framework 0.61.0 unchanged. Not seen, felt or heard in RAC2 yet.

## Controller rumble

`ryno_update` starts rumble pattern `D_L01_002B3B10` (PAL; `D_L01_002B3B90` on NTSC-U) at each volley, the same from V1 to V5. The
rest of the weapon's code, its missiles and V5's strike start none.

| Value | RAC3 | Here |
|---|---|---|
| Strength, both motors | 210 of 255 | authentic |
| Length | 10 ticks on NTSC-U | authentic |
| Length on PAL | not known: only NTSC-U data was at hand | 8 ticks, **assumed**: as long, in RAC3's usual 5 to 6 |
| Small motor, which is only on or off | on in 210 of 255 ticks, by a running sum (`func_L01_003F26E0`) | authentic (`src/shared/rumble.hpp`) |

It goes to the first controller through the SDK's `set_motors`, so the player's own rumble setting holds. It stops in menus and when a
level loads. Before 0.14.0 this mod started no rumble.

## The empty click

`ryno_update` plays sound 2 of the gun's class (6257, and the same sound in 7649) when he holds fire, may fire, has no ammo, the gun is
back from its recoil, and either the button went down in this tick or a volley was fired since the last click. So it clicks once a
press, and once by itself when the button is still down after the last volley. The wait between volleys does not matter then.

Volume 1228, pitch 381 and range 35 are RAC3's (row 2 of the class's sound table). Without RAC3's data it is `assets/empty.wav`, our own.
It fades with distance as this mod's other sounds do.

Correction: the Stage 8 notes said that RAC2's own click is used. By the framework's code none can play, because it keeps the fire button
from RAC2 for a weapon that fires itself. Whether one was heard in the game was not checked.

## The "ripple" of the screen: not built

`ryno_warp` (`func_L01_00382500`) is not a ripple. For 10 ticks after a volley RAC3 draws a copy of the finished picture, enlarged by about
6%, over the screen, through a mask that is strongest at the edges and nothing in the centre, at 50 of 128 at most.

No faithful way was found for a mod in RAC2:

- What a mod draws over the screen cannot read the game's picture.
- The SDK's `haze_set` wobbles, and most in its centre. That is another movement in the opposite place, so it would be a remake.
- RAC2's own code can draw copies of the picture, but OpenRAC redraws those as haze.

## Checked

Host tests, and three discs in a stand-in game: one volley gives 10 ticks of rumble (8 on PAL) and one stop, and two clicks (one by itself,
one for a press). The same with no RAC3 data. Address and undefined behaviour checks are clean.
