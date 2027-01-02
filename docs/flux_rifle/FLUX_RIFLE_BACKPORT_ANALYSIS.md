# Flux Rifle: how RAC3 does it

Read from the RAC3 decompilation (reference only) and the owner's own disc data. The Splitter Rifle is its fifth level, with the same gun. Function numbers are PAL's unless said
otherwise.

| What | Where in RAC3 |
|---|---|
| The gun and its scope each tick | `flux_scope_update` (`func_L01_00344D68`) |
| A shot | `flux_rifle_shot` (`func_L01_00345C08`), `flux_shot_spawn` (NTSC-U `func_L01_003463A0`) |
| The shot in flight, and its hits | `flux_shot_update` (`func_L01_00347348`), `flux_shot_hit` (`func_L01_003476D8`) |
| Where it lands | `flux_shot_landing` (NTSC-U `func_L01_00346EF0`) |
| Its trail | `flux_trail_ribbon_draw` (`func_L01_00348620`), `flux_trail_tubes_draw` (`func_L01_00348E30`), `flux_trail_sprites_draw` (`func_L01_003495F0`) |
| What goes with a shot through the scope | `flux_scope_beam_update` (`func_L01_0037CB68`), `flux_scope_beam_draw`, `flux_scope_beam_rings`, `flux_scope_beam_sparks` |
| How that beam is drawn | `fx_beam_rings`, `beam_piece_draw_lod`, `beam_piece_draw_two_pass` |

## What it does
1. **One strong shot a second**, 400 units a second fast, up to 128 units far. It leaves a trail in the colours of the level.
2. **First person is the scope.** R1 zooms in and R2 out. Ratchet turns slower the closer he looks. A red mark blinks while an enemy is under the crosshair.
3. **A shot through the scope brings a beam along**, which does damage of its own. So it can hurt the same enemy twice.
4. **From V2** the beam goes through the first enemy to what is behind.
5. **From V4** it blows up where it hits and hurts out to 2.5 units.
6. **V5 splits nothing in the code that was read.** Its name, damage, rounds and looks differ from V4's, and no rule was found that divides the shot.

## RAC2's side
- RAC2's own Pulse Rifle has the same scope: `UpdateScopedWeapon` in rac2-decomp (`src/levels/shared/weapons/update_scoped_weapon.c`) has the same steps, angles and turn
  speeds. So the zoom, the turning and the detail of distant things are set the way the game does it for its own gun.
- The framework lends only the looks of the Lancer and the Gravity Bomb. It has no scope of its own, so the mod draws the frame and sets the camera itself.
- R1 and R2 are read with OpenRAC's `on_pad`, as for the Plasma Whip.

## Open
- What the two other numbers of the weapon's row are for: +0x70, which is 0, so the ball of 2.0 at the landing hurts nothing; and +0x74, which is half the damage.
- Where in RAC3's story it is first sold.
