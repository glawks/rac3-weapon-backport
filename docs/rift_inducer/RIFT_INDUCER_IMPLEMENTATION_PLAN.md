# Rift Inducer implementation plan

**Status: the owner approved Stages 0 to 5 on 2026-12-23 and Stage 6 on 2026-12-24.** Stages 0 to 2 are done
([0](RIFT_INDUCER_STAGE0_RESULTS.md), [1](RIFT_INDUCER_STAGE1_RESULTS.md), [2](RIFT_INDUCER_STAGE2_RESULTS.md)), and the owner has seen
Stage 2 work in RAC2. Stages 3 to 6 are built ([3](RIFT_INDUCER_STAGE3_RESULTS.md), [4](RIFT_INDUCER_STAGE4_RESULTS.md),
[5](RIFT_INDUCER_STAGE5_RESULTS.md), [6](RIFT_INDUCER_STAGE6_RESULTS.md)) and not yet seen in RAC2. Later stages each wait for
approval. Based on [the analysis](RIFT_INDUCER_BACKPORT_ANALYSIS.md) and
[the assessment](RIFT_INDUCER_COMPATIBILITY_ASSESSMENT.md).

## Summary

- **One weapon:** the Rift Ripper is the Rift Inducer's V5, as in RAC3. They share ammo, XP and settings.
- **Difficulty:** moderate. There is no homing and there are no volleys. The new work is the hole and swallowing. The hard part is the lens.
- **Framework:** no change needed. It uses 0.61.0, as the RY3NO does.
- **Reuse:** RAC3 asset loading, sounds, rumble, particles, collision and the "remove an enemy as killed" code are already in `src/shared/`.

## Rules kept from the RY3NO

- The same mod, `rac3-weapons`, on `rac3-backport`. Its own folder `src/weapons/rift_inducer/`, on/off setting, ammo, XP and balance.
- Weapon id `rac3-weapons/rift-inducer`. It goes into saves, so it never changes.
- RAC2 balance is the default and RAC3 is the alternative. Both run the same code. Every value is labelled authentic, approximate or adjusted.
- RAC3's rules are ported 1:1 where possible, and each deviation is reported.
- RAC3 assets come from the player's own data. Without them the weapon still works with this mod's own looks.

## Balance

- **RAC3 mode:** the original numbers, once read.
- **RAC2 mode, proposed:** the same rules, with the damage number set for RAC2's health. Ordinary enemies should be swallowed from V1, tougher
  ones later, and bosses never.

## Stages

Each ends with a build, host tests, a report of branch and commit, and an in-game check by the owner.

| Stage | Work | Files | Done when |
|---|---|---|---|
| **0. Data and probe** | Read rows 95 to 99, tuning values, sounds and models. Try the lens in RAC2 | docs, `probe/` | values are in the docs and the lens route is chosen |
| **1. Room for a second weapon** | Split `src/mod.cpp`, register the Rift Inducer with its settings | shared files, agreed with the RY3NO thread | RY3NO's tests still pass; both weapons can be held, switched off and saved |
| **2. The shot** | Firing, flight, opening in the air or at a wall, at most six, closing | `rift_inducer/` | a simple marker opens and closes where it should |
| **3. The black hole** | Catching, pulling, spinning, shrinking, swallowing; crates; XP and bolts | `rift_inducer/`, `game_enemies.hpp` | enemies vanish and count as killed; strong ones are left alone |
| **4. Rift Ripper** | V5's bolts and their damage | `rift_inducer/` | strong enemies are worn down, then swallowed |
| **5. Looks and sounds** | Flight, lens, rings, rays, smoke, gun models, muzzle, sounds, rumble | `rift_inducer/`, `assets/` | the owner approves the look, with and without RAC3 data |
| **6. Shop and balance** | Price, planet, icon, pictures, both modes | `rift_inducer/` | bought and refilled in RAC2 |
| **7. Compatibility** | Three discs, both weapons together, a long session, saves without the mod | fixes only | checklist passed |

Stage 1 is the only one that changes much shared code. After it the two weapons can mostly be worked on side by side.

## Needed from the owner

- Approval of this plan.
- For Stage 0, the computer with the prepared RAC3 data switched on, with read-only access to `rac3/data`, as for the RY3NO.
