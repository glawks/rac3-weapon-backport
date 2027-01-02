# Holo Shield Glove implementation plan

All on `rac3-backport`. The weapon lives in `src/weapons/holo_shield/`, with its own switch, ammo, XP and balance. It is built in one go and delivered as one test build.

1. **Shared:** the gate for several weapons, models with colour, his health. The older weapons must stay the same. Done.
2. **Rules:** balance for both modes, trigger, throw, shield, draining, answers, tested with both discs' tick rates. Done.
3. **Stopping shots:** the hidden moby, and a fallback where a level has nothing to make it of. Done.
4. **Looks and assets** from the player's RAC3, with this mod's own stand-ins. Done.
5. **In the game:** glove, sounds, vendor, settings. Done.
6. **Playtest** by the owner, then corrections. Open. It stays off `main` until then.

Not part of this plan: merging, releasing, framework changes.
