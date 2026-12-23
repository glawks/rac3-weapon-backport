# RY3NO: the glow on the gun pulses

`rac3-weapons` 0.13.0, with framework 0.61.0 unchanged. The owner noticed that in RAC3 the glow on the gun comes and goes, at V1 to V4
and at V5, and that ours did not.

## What RAC3 does

Confirmed from its code. `func_L01_004E3650` (`src/levels/shared/L01_004E2988.c`, PAL) and `func_L01_004DF888` (`src/us/levels/`,
NTSC-U) set the glow colour (+0x78) of the gun in hand each tick, by item. Item 151, the RY3NO, has one case for all five levels, and
nothing in it reads the level:

| Value | NTSC-U | PAL | Here |
|---|---|---|---|
| Phase, a tick | 0.040724352 | 0.0488692224 | authentic, by disc |
| Colour | 0x2F2F2F to 0xAFAFAF by `sin(phase) * 0.5 + 0.5` | the same | authentic |
| One pulse | 2.57 s | 2.57 s | follows from the two above |
| Begins, after he draws it | 23 ticks | 19 ticks | authentic, by disc. RAC2's own count is used |
| Before that | the class's own 0x787878 (+0x40, set by `func_L01_00446058`) | the same | authentic value |

A colour of 0x80 shows the picture as it is, so the glow goes from 0.37 to 1.37 of its picture's brightness. Up to 0.12.0 ours stayed
at 0x787878, 0.94.

## How it is done

The framework's model of a weapon takes no tint, and a mod cannot change a material while the game runs. So each level's gun is now two
models made from the same file: everything that does not glow, which the framework holds as before, and what glows, which this mod fixes to
the same place in his hand with the same movements (`src/shared/held_prop.hpp`) and tints each tick (`GunGlow` in `gun.hpp`).
OpenRAC places both from the same joint as it draws, so neither lags. The framework needed no change. The menu's model and
the pictures keep a steady glow.

## Differences from RAC3

- RAC3 has one phase for every weapon that pulses. This one is the RY3NO's alone, so it can start elsewhere in the pulse when he takes the gun out.
- RAC3 blends the colours in whole steps of 1/128. Here they are not rounded.
- If OpenRAC had none of its 256 props left, the glowing parts would be missing in that level. The log says so. It has not happened in any test.
- Without RAC3's data the Lancer is held, with its own look, as before.

## Checks

| Check | Result |
|---|---|
| Build for Linux and Windows, 11 of 11 host tests, among them the pulse's range and length on both rates | pass |
| The owner's five guns: each triangle is in one of the two models, none lost, same movements and joints | pass |
| Stand-in host, three discs: all levels pulse 47 to 175, one glow at a time, gone with the gun, in menus, over 50 level loads, no prop to be had | pass, also with memory checks |
| Registering with the real framework in a stand-in host, three discs, both modes | pass. The glow itself ran against a stand-in for the framework |
| An hour of play time in a stand-in host, three discs | pass |
| In RAC2: how it looks | **not seen yet** |
