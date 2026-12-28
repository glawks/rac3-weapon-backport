# RY3NO Stage 5 results

`rac3-weapons` 0.5.1: with the RY3NO in hand, the enemies and crates ahead are marked, and a volley is shared out between
them. The framework is 0.58.0, unchanged. The owner ran 0.5.0 in RAC2: missiles seem to go to several enemies, but
the mod's marks did not show. 0.5.1 fixes that, and the owner has seen them in RAC2.

## Picking targets

All authentic, from `ryno_update` and `gun_aim_target` (`func_L01_004501E8`), unless noted. RAC2's `SelectBestTargetInCone`
(`func_002AF580`), which its RYNO II uses, does nearly the same.

| | Value |
|---|---|
| Who | enemies with health left, and breakables (classes 500 to 540), that were drawn in the last frame |
| Where | within 48 units of the gun, in a cone around the hero's aim: 45 degrees to each side, up and down, narrowing to 25 at the far end |
| Order | straight ahead before the side, near before far, every breakable after the enemies |
| In sight | the best one must be. Those ranked after it are not checked |
| How many | 8 at V1, 16 from V2 |
| Shared out | one missile each, best first, and all that are left to the best |
| A breakable just in front of the gun | takes the first missile. Approximation: found by its bounding sphere |

The selection runs in the mod over OpenRAC's moby list, not by calling the game's function. RAC3 also keeps claims on
targets for 17 ticks. Volleys are at least a second apart, so no claim ever reaches the next one, and the mod has none.

## Homing

- **It is weak, as in RAC3.** A missile is aimed at its target when it is fired and does not turn after that.
- Within 5 units of the target it is also pulled straight at it, as fast again as it flies.
- A target that dies, goes, or is no longer drawn is dropped. The missile flies on and takes no other.
- With no target, missiles fly where the hero aims, as before.
- V5 fired V4's volley, with its targets, until [Stage 7](RY3NO_STAGE7_RESULTS.md).

## Marks

Green marks turn on the targets, as in both games, with their colour, turning speed and fall in size with distance. The
mark is our own mesh (`assets/marker.glb`), made to look like RAC2's, with its own base size. RAC2's is drawn by `hud_add_moby_marker`, whose calling
convention in the port is not confirmed.

- **0.5.0 drew none of them.** They need the camera, and OpenRAC's `camera_view` exists only for the first game: on RAC2 it
  always answers no. The first person aim of Stage 3 used it too, so it never ran and those shots took the ordinary aim.
  0.5.1 reads the camera where RAC2's own guns do, `g_camera_l00_position` and `g_cam_follow_matrix`, and logs an error
  if there is no camera there.
- **One mark may be the Lancer's.** The RY3NO borrows the Lancer, which marks its one target by itself. That is the single
  mark the owner saw in 0.5.0. From 0.6.1 the mod keeps the Lancer from picking a target
  while the RY3NO is in hand (`lancer_update`'s search timer and target), so that mark should be gone. Not yet run in RAC2.

## Differences from RAC3

- No target lock. Stage 6 found that RAC3's RY3NO does not have one either ([results](RY3NO_STAGE6_RESULTS.md)).
- The sight check uses RAC3's rule. RAC2's own guns also see through some classes in a list of theirs.

## Splash that seems to follow the missiles' path

The owner saw crates break in RAC2 mode with no missile visibly on them. Both modes share one code path, and V5 differs from
V1 in what splash does: from V2 on it does the full damage, 350 to 500, to everything within 4 units of where a missile
ends, through walls too. **Corrected in [Stage 7](RY3NO_STAGE7_RESULTS.md):** in RAC3 that reach is for enemies only. V1's splash does 30. There is no explosion to show it yet. This
is what the code does; that it explains what was seen is likely, not proven.

## Checks

| Check | Result |
|---|---|
| Build for Linux and Windows x86-64 | pass |
| Range, cone, order, limit, sight, and the angle's half turn | pass |
| Volleys shared between none, one and three targets, with and without a breakable in front | pass |
| Missiles keep their course, are pulled in within 5 units, and fly on once the target dies | pass |
| The built mod in a stand-in host on all three discs: marks, homing, a target that dies, marks gone with the gun | pass, with made-up mobys |
| In RAC2, 0.5.0: missiles go to several enemies | seems so to the owner |
| In RAC2, 0.5.0: a mark on each target | **failed**, fixed in 0.5.1 |
| In RAC2, 0.5.1: a mark on each of five crates | pass, by the owner's screenshot |
| In RAC2, 0.5.1: first person aim | **not reported** |
