# Spitting Hydra implementation plan

All on `rac3-backport`. The weapon lives in `src/weapons/spitting_hydra/`, with its own switch, ammo, XP and balance. It is built in one go and
delivered as one test build.

1. **Shared:** the lightning out of the Rift Inducer's folder, unchanged in what it does. Done.
2. **Rules:** balance for both modes, charge, targets, arcs, strike, bolt, tested with both discs' numbers. Done.
3. **Looks and assets** from the player's RAC3, with this mod's own stand-ins. Done.
4. **In the game:** hits, targets, the gun in hand, settings. Done.
5. **Playtest** by the owner, then corrections. Open. It stays off `main` until then.

Not part of this plan: merging, releasing, framework changes.
