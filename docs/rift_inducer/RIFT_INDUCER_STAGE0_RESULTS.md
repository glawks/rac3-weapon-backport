# Rift Inducer Stage 0 results

**Partly done.** The owner ran the lens test in RAC2 on 2026-12-23, and way B is chosen. RAC3's data has not been read: it is on the owner's
computer, which could not be reached that day.

## Still to read from RAC3's data

- Weapon table rows 95 to 99: damage, prices, XP steps, starting and crate ammo.
- The tuning values `D_L01_001DDA70` to `D_L01_001DDAF8` and the rumble pattern `D_L01_002B3A40` (PAL names).
- Models 6250, 6251 and 7271 with their parts, the icon, the texts and the sounds.

## The lens

RAC3 draws the hole over a copy of the frame, bent. RAC2 has the same kind of routine: `gfx_draw_billboard_quad_with_uv`
(`func_002820D0`) draws a mask (effect picture 59), then the frame copy (texture -1) with its texture places moved inwards.

| Way | What it uses | For | Against |
|---|---|---|---|
| A | `func_002820D0` | the game's own, closest to RAC3's | OpenRAC may not mask it as the console did |
| B | 120 quads through `draw_world_quad` (`func_00280B90`), texture places from `gfx_world_to_screen_unit` (`func_0027C768`) | no mask needed: the rim fades by its own opacity, and the bend is ours to shape | 120 quads for each hole |
| C | the SDK's `haze_set` | simple and supported | a wobble, not a lens |

### What the owner's pictures show

All three draw, so a mod can put a bent copy of the frame into the world from its frame callback.

- **A:** a square with hard edges, holding a shifted copy of the picture, the hero included. The mask does nothing.
- **B:** a round, magnified patch. Towards the rim the bent and the plain picture show through each other.
- **C:** strong swirls and waves, not a pull towards a middle.

**B is the way to go.** `func_L01_00376490` draws RAC3's lens as 32 wedges around the hole's middle, each with a mask
(picture 77) and then the frame copy, whose texture places at the middle move towards the wedge's rim by up to 0.6. B can
use the same wedges and the same texture places. Only the mask must be replaced, by each corner's opacity, as A shows that
RAC2's mask pass does not work here. That is one deviation. RAC3's four turning rings (`func_L01_00376178`, picture 54)
use the same two passes and need the same answer.

Not reported yet: whether the bent picture lags while the camera turns.

### How it works

From OpenRAC's source (6058761):

- `draw_world_quad` keeps a quad until the next picture is made. A mod's frame callback runs after one picture and before
  the next, and nothing empties the list in between, so what it draws should appear one tick later.
- A quad with the frame copy's texture is drawn from a snapshot of the picture so far (`frame_copy_texture`).
- **Possible fault to look for:** the texture places come from the last tick's camera, so the bent picture may lag while
  the camera turns.

The names on each disc, from OpenRAC's `release_names.json`:

| Function | `ntsc` | `pal` | `ntsc2` |
|---|---|---|---|
| `gfx_draw_billboard_quad_with_uv` | `func_002820D0` | `func_00282990` | `func_00282A80` |
| `draw_world_quad` | `func_00280B90` | `func_00281450` | `func_00281540` |
| `gfx_world_to_screen_unit` | `func_0027C768` | `func_0027CC50` | `func_0027CDC8` |

The test is row 4 of the [probe](../../probe/README.md) 0.2.0. It builds for Linux and Windows.
