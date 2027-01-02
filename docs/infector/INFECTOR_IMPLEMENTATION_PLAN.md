# Infector implementation plan

All on `rac3-backport`. The weapon lives in `src/weapons/infector/`, with its own switch, ammo, XP and balance. It is built in one go and delivered as one test build.

1. **Shared:** landing place out of the Nitro Launcher, flat smoke, see-through props, `gate.hpp` for OpenRAC's two calls. The older weapons' drawing must stay the same. Done.
2. **Rules:** balance for both modes, blobs, bomb, infection, tested with both discs' numbers. Done.
3. **Looks and assets** from the player's RAC3, with this mod's own stand-ins. Done.
4. **In the game:** turning enemies, hits, the gun in hand, sounds, vendor, settings. Done.
5. **Playtest** by the owner, then corrections. Open. It stays off `main` until then.

Not part of this plan: merging, releasing, framework changes.
