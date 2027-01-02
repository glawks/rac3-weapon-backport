# N60 Storm implementation plan

All on `rac3-backport`. The weapon lives in `src/weapons/n60_storm/`, with its own switch, ammo, XP and balance. It is built in one go and
delivered as one test build.

1. **Shared:** the shock mod, its drawing and the repeated-hit rule, out of the Shock Blaster, whose drawing must stay the same. Done.
2. **Rules:** balance for both modes, firing, bullets of both guns, tested with both discs' numbers. Done.
3. **Looks and assets** from the player's RAC3, with this mod's own stand-ins. Done.
4. **In the game:** aim, hits, the gun in hand, sounds, vendor, settings. Done.
5. **Playtest** by the owner, then corrections. Open. It stays off `main` until then.

Not part of this plan: merging, releasing, framework changes.
