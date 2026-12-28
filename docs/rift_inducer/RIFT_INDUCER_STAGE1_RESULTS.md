# Rift Inducer Stage 1 results

`rac3-weapons` 0.15.0 has room for several weapons and registers the Rift Inducer with the framework (0.61.0, unchanged).
**It does not fire.** Not run in RAC2 yet.

## The split

| File | What is in it |
|---|---|
| `src/mod.cpp` | finds the framework, adds each weapon that is on, runs them each tick |
| `src/shared/weapon.hpp` | what a weapon must answer: `leave_level`, `enter_level`, `tick`, `idle`, `draw_over` |
| `src/shared/session.hpp` | what all of them need: hero, world, camera, muzzle, firing pose, hits through the framework, removing enemies, rumble |
| `src/weapons/ry3no/play.hpp` | the RY3NO's side of the running game, moved from `src/mod.cpp` |
| `src/weapons/rift_inducer/` | the Rift Inducer |

For the RY3NO three things differ: a RY3NO that is switched off no longer makes its props, the controller's motors are
set at the end of the tick rather than in its middle, and the log no longer gives the weapon's number.

## Values

| | RAC2 mode (default) | RAC3 mode |
|---|---|---|
| Max ammo, V1 to V5 | 8, 8, 10, 10, 12: RAC3's own, not tuned | 8, 8, 10, 10, 12: authentic |
| Starting ammo | 8: RAC3's own | 8: authentic |
| XP points to V2, V3, V4, V5 | 800, 2,400, 6,400, 12,400: RAC3's own, not tuned | 800, 2,400, 6,400, 12,400: authentic |
| Rounds from a crate | 1: RAC3's own | 1: authentic |

0.15.0 to 0.15.3 had placeholders for all but the max ammo, as RAC3's data had not been read. The two modes stay the same
until damage and prices come in and RAC2 mode is tuned (Stages 3 and 6).

It has the Lancer's model and icon, a description of ours and no price, so vendors do not sell it.

## Checks

| Check | Result |
|---|---|
| Build for Linux and Windows x86-64 | pass |
| All 12 host tests, the RY3NO's unchanged ones among them | pass |
| Both weapons in the framework's own registry: own ammo, XP and level, in one save, with either switched off, and a save from before | pass |
| 0.14.0 and 0.15.0 in a stand-in host, Rift Inducer off: the same calls to OpenRAC, but for the motors' place in the tick (3 discs, 2 modes; V1, V2 and V5 firing) | pass |
| Same host: each weapon off, both off, framework missing | pass |
| In RAC2: both held, switched off, saved and loaded; the RY3NO plays as before | **not run** |

The stand-in host is a scratch program and is not in the repository. It answers with fixed values, so it shows that the
RY3NO asks for the same things, not how they look.
