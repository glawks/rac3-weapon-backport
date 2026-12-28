# RY3NO Stage 8 results

Stage 8 comes in two parts. **Part 1**, `rac3-weapons` 0.8.0, is the effects, the missiles' look and the sounds, all in this
mod with framework 0.58.0 unchanged. **Part 2**, `rac3-weapons` 0.9.0 and 0.9.1, is RAC3's own gun at each level. It needs framework
0.59.0, which is **not released**: it is commit 9942544 on the framework's branch `claude/project-thread-hcpq3o`.

## Part 1: how it is made

RAC2 still has the particle routines RAC3's come from. So the effects are RAC3's code followed step by step, calling
RAC2's routines with RAC3's numbers (`src/weapons/ry3no/effects.cpp`, `src/shared/game_particles.hpp`).

| RAC3 routine | What | RAC2 routine (NTSC-U name in rac2-decomp) |
|---|---|---|
| `func_L01_0046A610` | sparks, smoke | `part_spawn_burst`, `func_002C16C0` |
| `func_L01_0046FB40` | a picture that grows and fades | `part_spawn_gravity_fade`, `func_002C65A0` |
| `func_L01_004713C8` | flames that fly off | `part_spawn_fading_drift`, `func_002C7970` |
| `func_L01_00470C78` | flashes that swell | `part_spawn_ground_effect`, `func_002C2210`, adjusted afterwards |
| `func_L01_004660F8` | streaks | `part_spawn_streak_effect`, `func_L00_00333F90` |
| `func_L01_002F9578` | the shell around a blast | `part_spawn_shockwave_ring`, `func_00308408` |

| Effect | RAC3 source | Levels |
|---|---|---|
| Ten streaks and ten sparks at the gun | `func_L01_00382890` | all |
| Grey smoke / orange smoke | `func_L01_00384F48` / `func_L01_003DE1D8` | V1 / V3 to V5 |
| Blue glow / orange glow | `func_L01_00409B08` | V1 / V2 to V5 |
| Ribbon | `func_L01_003DE510` | V2 to V5 |
| Blue blast with a shell | `func_L01_003303B8`, `func_L01_00331230` | V1 |
| Orange burst | `func_L01_003DD9C8` | V2 to V5 |
| Rays with their texture, and the white flash | `func_L01_0040A8C0`, `func_L01_003DF558` | V5 |

From V2 on a missile that only meets enemies shows **no** burst. That is RAC3's own rule (`func_L01_003DDDA8`).

## From the player's own RAC3

Read at the start with `reads_games: ["rac3"]`, written into `rac3/` in this mod's folder, and made again after an update.
Nothing of RAC3 is in the package. Each row falls back on its own, and the log says which was used.

| Part | Source | Without RAC3 |
|---|---|---|
| Pictures of the glow, ribbon and rays (effect pictures 44, 43, 14) | `iso_data/rac3/lumps/levels/01/level.bin` | our own (`tools/make_meshes.py`) |
| V1 missile, class 6259 | `port/<version>/level_01/mobys/moby_6259.glb` | our own dart |
| V2 to V5 missile, class 7630 | `port/<version>/level_01/mobys/moby_7630.glb` | our own dart |
| Launch sounds: gun class 6257, sounds 1 and 3 | `lumps/toc.bin`, `lumps/global/006.bin` | our own (`tools/make_sounds.py`) |
| V1's blast (class 6259), V5's charge and kill (class 500, sounds 1 and 2) | the level's sound bank | our own |

RAC3's sounds are small scripts. `src/shared/rac3_data.cpp` plays them into `.wav` files, with the volume, pitch, pan and envelope
rules OpenRAC's own player has. Where RAC3 picks at random, there are two or three versions to pick from.

## Differences from RAC3

- **Not there:** the zoom at the screen's edges ([why](RY3NO_FEEDBACK_RESULTS.md)). Controller rumble and RAC3's click when empty were added in 0.14.0. How V2 to V5 kill was added in 0.12.0: [enemy deaths](RY3NO_DEATHS_RESULTS.md).
- The rays' texture does not move along them: a mod cannot do that to a mesh.
- The three layers of a glow flicker together, not each by itself.
- The particles use RAC2's versions of the pictures. For five of the nine, RAC2 uses the same list entry in its own blasts. **Assumed:** entries 1, 3 and 4 of list 0x5C and entry 0 of list 0x5B are the same picture in RAC2.
- When a burst reaches several things that are no enemies, RAC3 draws one for each. This draws one.
- How sounds fade with distance is an **approximation**: straight down to nothing at RAC3's own range (35 to 75 units), squared.
- The slow waves in volume some sounds have are left out, and a sound louder than a file can hold is made quieter as a whole.
- V5's flash lies over the HUD as well. Whether RAC3's does was not checked.

## Checks

| Check | Result |
|---|---|
| Build for Linux and Windows x86-64 | pass |
| Host tests: 9 of 9, among them the counts and numbers of every effect at both rates, and reading made-up and damaged files | pass |
| Reading the owner's RAC3: three pictures equal to an independent decode, five sounds | pass. The V1 missile's texture was not available here, so its copy was only tested to fall back |
| The built mod in a stand-in host, three discs, with and without RAC3 data: arguments of every particle call in range, meshes and sounds found | pass, against stand-ins for the game's routines |
| The built mod with the real framework 0.58.0 in a stand-in host, three discs, both modes | pass: accepted |
| How any of it looks or sounds in RAC2, and its cost | **not tested yet** |

## Part 2: the gun

### Framework 0.59.0

| Change | What |
|---|---|
| F1 | Descriptions shorter than the framework's own are accepted, back to 0.37.0's. What they lack counts as 0 |
| F2 | `model_source` without `model_game` is a `.glb` in the registering mod's own folder |
| F4 | `level_model_source` and `level_model_scale`: a model for each level, changed at once on a level-up |

Besides these, the framework keeps the props it made until the next level load. It used to make a new one at every change between
weapons with models of their own, and OpenRAC has 256 for all mods. Nothing in it knows of RAC3.

### The models

| Level | RAC3's model | Source |
|---|---|---|
| V1 | class 6257 | `port/<version>/level_01/mobys/` |
| V2, V3, V4 | the same with part 200114, then 200113, then 200112 | `ryno_update` sets `m+0x7C` to 4, 6 and 7 |
| V5 | class 7649 | the row's held class |

- The mod puts each level's pieces together into one file in its `rac3/` folder (`src/shared/gltf.cpp`). Without RAC3's data the Lancer is held, as before.
- **Place in the hand:** no turn and no offset. Both games copy the hand joint's axes to the gun, and both use the muzzle (0.513, -1.0, 0.183).
  **Assumed:** that RAC3's Ratchet has his hand joint turned as RAC2's has.
- **Glow:** the glowing faces get a material of their own at 0x787878, both classes' own glow (+0x40), whatever the light. They lose OpenRAC's
  glow mark (`_LIGHT_SLOT` -2): `mesh.vert` paints marked vertices in the instance's glow colour, which a prop always has as black
  (`moby_ambient` w = 1). 0.9.0 kept the mark, so the owner saw black parts in RAC2; 0.9.1 takes it off. With OpenRAC's enhanced lighting the
  glow's strength still follows the light around it. Until 0.13.0 it was steady: [the glow's pulse](RY3NO_GLOW_RESULTS.md).
- **Movements:** RAC3's own three: it unfolds as he draws it (0.27 s, V5 0.37 s), rests, and recoils at each volley (0.27 s, V5 0.3 s).
- **Light at the muzzle:** RAC2's moving light, with RAC3's reach of 8 and its colour. RAC3 shows it for a quarter of a second once the recoil is over, and so does this.
  0.8.0 lacked it.

### Differences from RAC3

- The Lancer still runs underneath, unseen. In first person its ring in the middle of the screen is expected to stay (from the code, not yet seen): having the RY3NO's own gun does not remove it, unlike what the Stage 6 notes expected.
- The icon is still the Lancer's ([Stage 9](RY3NO_STAGE9_RESULTS.md) changes it).

### Checks

| Check | Result |
|---|---|
| Framework: build for Linux and Windows, 3 of 3 host tests, among them older and newer descriptions and a level-up in hand | pass |
| Mod: build for Linux and Windows, 10 of 10 host tests | pass |
| The five guns put together from the owner's RAC3 data and drawn to a picture | pass: complete, glow bright |
| Mod and framework together in a stand-in host, three discs, both modes: five models taken | pass |
| Movements and light in a stand-in host, three discs | pass, against stand-ins for the game's routines |
| An older mod (0.8.0, built against 0.58.0) with framework 0.59.0 | pass: accepted |
| The gun in RAC2 (0.9.0 and 0.9.1, the owner's pictures of V1, V2 and V5): place in the hand, glow | looks right |
| Sounds in RAC2 | the owner: good, in line with the game's own, at launch and on impact |
| V2's missiles in RAC2 | the owner: they change to V2's look. They left his hand instead of the barrel: fixed in 0.10.0 |
| A crate pickup in RAC2 | the owner: gives 1 round |
| In RAC2: V3's and V4's guns, movements, the light at the muzzle | **not reported yet** |
