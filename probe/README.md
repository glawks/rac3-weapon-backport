# Stage 0 probe

A development mod that answers questions the weapons need settled before their code is written. **It is not a
weapon, is never released, and changes no save or game value.**

Its tab in OpenRAC's menu is "RAC3 probe". Load a level, stand on flat, open ground, then pick each row:

1. **Check line collision** casts rays with RAC2's own line test (`CollLine`) down and around the hero.
2. **Time test missiles** flies 16, 32, 48 and 64 of our own plain missiles for a few seconds each. Each one makes a
   line test and moves a prop every tick.
3. **Show RY3NO models** copies the models from your own prepared RAC3 data into this mod's folder and lines them up
   ahead of the hero: V1, V4, RYNOCIRATOR, then the two missiles. Pick it again to clear them.
4. **Show the next lens** puts a disc that bends the picture 7 units ahead of the hero, for the Rift Inducer's black
   hole. Each press goes on: A is RAC2's own routine, B a mesh of ours, C OpenRAC's heat haze, then off.

Results go to the session log and to `results.txt` in the mod's own data folder (`mod-data/rac3-weapons-probe/`).

| Disc | `CollLine` |
|---|---|
| NTSC-U v1.01 (`ntsc`) | `func_002761F8` |
| PAL (`pal`) | `func_00276098` |
| NTSC-U v2.00 (`ntsc2`) | `func_00276208` |

The names come from rac2-decomp and OpenRAC's `release_names.json` for each disc.
