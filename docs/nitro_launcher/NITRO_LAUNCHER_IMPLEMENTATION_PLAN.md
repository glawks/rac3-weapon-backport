# Nitro Launcher implementation plan

All on `rac3-backport`. The weapon lives in `src/weapons/nitro_launcher/`, with its own switch, ammo, XP and balance. The owner asked for progress
without testing in between, so the stages are built in one go and delivered as one test build.

1. **Rules:** balance for both modes, trigger, throw, charge, blasts, cloud, small shots, tested at 50 and 60 ticks a second. Done.
2. **Looks and assets:** effects, sounds, guns, models and icon from the player's RAC3, with this mod's own stand-ins. Done.
3. **In the game:** hits, targets, the mark, the gun in hand, settings, the mod's list of weapons. Done.
4. **Playtest** by the owner, then corrections. Open.

Not part of this plan: merging, releasing, framework changes.
