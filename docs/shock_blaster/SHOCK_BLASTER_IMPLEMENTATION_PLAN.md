# Shock Blaster implementation plan

All on `rac3-backport`. The weapon lives in `src/weapons/shock_blaster/`, with its own switch, ammo, XP and balance. It is built in one go and
delivered as one test build.

1. **Shared:** each of RAC3's pictures is kept once for all weapons; `cubic` moved to `shared/vec.hpp`. Done.
2. **Rules:** balance for both modes, shot, charge, beam, shock mod, tested with both discs' numbers. Done.
3. **Looks and assets** from the player's RAC3, with this mod's own stand-ins. Done.
4. **In the game:** hits, the gun in hand, sounds, vendor, settings. Done.
5. **Playtest** by the owner, then corrections. Open. It stays off `main` until then.

Not part of this plan: merging, releasing, framework changes.
