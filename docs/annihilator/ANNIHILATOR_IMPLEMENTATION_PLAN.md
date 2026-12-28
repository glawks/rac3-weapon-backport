# Annihilator implementation plan

All on `rac3-backport`. The weapon lives in `src/weapons/annihilator/`, with its own switch, ammo, XP and balance. The owner asked for progress
without testing in between, so the stages are built in one go and delivered as one test build.

1. **Shared:** RAC3's explosion, the bounce, the glow and band of light. Done.
2. **Rules:** balance for both modes, trigger and lock, rockets, mines, small rockets, tested at 50 and 60 ticks a second. Done.
3. **Looks and assets:** effects, sounds, guns, models and icon from the player's RAC3, with this mod's own stand-ins. Done.
4. **In the game:** hits, targets, the gun in hand, settings, the mod's list of weapons. Done.
5. **Playtest** by the owner, then corrections. Open.

Not part of this plan: merging, releasing, framework changes.
