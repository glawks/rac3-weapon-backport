# Qwack-O-Ray implementation plan

All on `rac3-backport`. The weapon lives in `src/weapons/qwack_o_ray/`, with its own switch, XP and balance. It is built in one go and delivered as one test build.

1. **Shared:** easing functions out of the Agents of Doom's walker. The older weapons must stay the same. Done.
2. **Rules:** balance for both modes, trigger, lock, ray, ducks, eggs, tested with both discs' tick rates. Done.
3. **Looks and assets** from the player's RAC3, with this mod's own stand-ins. Done.
4. **In the game:** turning an enemy, gun, ducks, bar, sounds, vendor, settings. Done.
5. **Playtest** by the owner, then corrections. Open. It stays off `main` until then.

Not part of this plan: merging, releasing, framework changes.
