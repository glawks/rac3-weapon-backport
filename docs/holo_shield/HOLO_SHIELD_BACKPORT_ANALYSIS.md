# Holo Shield Glove: how RAC3 does it

Read from the RAC3 decompilation (reference only) and the owner's own disc data. The Ultrashield Launcher is its fifth level, with a glove of its own.

| What | Where in RAC3 |
|---|---|
| The glove each tick, and the throw | `holo_glove_update`, `holo_shield_spawn` |
| The shield: flight, unfolding, hits, answers, end | `holo_shield_update` (`src/levels/shared/ui/holo_shield_update.c`) |
| What it stops | `moby_list_coll_on`, `moby_list_coll_off` |
| Draining | `holo_links_update`, `holo_link_add`, `holo_drain_update`, `holo_link_draw`, `holo_link_ribbon_draw` |
| V5's pulses | `holo_pulse_spawn`, `holo_pulse_update`, `holo_pulse_beam_draw`, `holo_pulse_hit_burst` |
| How it looks | `holo_wall_draw_v1`, `holo_hit_draw_v1`, `holo_fold_draw_v1` and the same with `_v3`, `holo_quad`, `holo_masked_strip` |
| The landing mark | `landing_marker_draw` |

## What it does
1. **It throws a shield** that lands 5 units ahead (8 in first person), hurts what it lands on, and unfolds to an oval of about 4.2 by 2.5 units. At most four stand at once. Where the ground is too steep the
   mark is red, and the glove refuses.
2. **The shield stops enemies' shots, and lets the hero's own through.** It has a collision mesh that is off most of the time. Each enemy shot switches it on around its own test.
3. **It stands for 15 seconds or 4 hits**, or until he is 35 units away. For half a second after a hit, more hits cost it nothing. It blinks for the last 4 seconds.
4. **From V2 on it drains**: while he is hurt and within 5 units, he gets back one health every ¾ of a second, which costs the shield one hit each. An enemy within 6 units loses 1 every 3 seconds.
5. **V3 and V4 answer a hit with lightning** at one enemy within 7.5 units.
6. **V5 answers with up to three pulses**, each at another enemy within 16 units.

The game's text calls V4 stronger. In the code only its damage and looks differ from V3's.

## RAC2's side
- RAC2's shots know nothing of such a mesh, and nothing in RAC2 switches one on for them.
- Its line test (`CollLine`, NTSC-U `func_002761F8`) reads a moby's collision mesh from +0x98, and the result names the moby that was met. So a hidden moby with a mesh of this mod's own can stop
  a shot the way a wall does, if it is there only while the game updates an enemy's shot.
- OpenRAC's `on_moby_update` calls a mod before and after each update. The Infector already uses it through `shared/gate.hpp`.
- RAC2's gloves are held and thrown from as the Agents of Doom already do.

## Open
- The number of hits is worked out from a field that is 0 on both discs, so the code falls back to 4. Whether something else sets it in the running game was not seen.
- Where in RAC3's story it is first sold.
