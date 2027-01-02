# Flux Rifle implementation plan

All on `rac3-backport`. The weapon lives in `src/weapons/flux_rifle/`, with its own switch, ammo, XP and balance. It is built in one go and delivered as one test build.

1. **Shared:** the rings, the overlay under the HUD, whether he looks through a scope. The older weapons' drawing must stay the same. Done.
2. **Rules:** balance for both modes, trigger, zoom, shot, beam, hits, tested with both discs' tick rates. Done.
3. **Looks and assets** from the player's RAC3, with this mod's own stand-ins. Done.
4. **In the game:** gun, scope, sounds, vendor, settings. Done.
5. **Playtest** by the owner, then corrections. Open. It stays off `main` until then.

Not part of this plan: merging, releasing, framework changes.
