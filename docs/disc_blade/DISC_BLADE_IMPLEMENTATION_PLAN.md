# Disc Blade Gun implementation plan

All on `rac3-backport`. The weapon lives in `src/weapons/disc_blade/`, with its own switch, ammo, XP and balance. The owner asked for progress
without testing in between, so the stages are built in one go and delivered as one test build.

1. **Rules:** balance for both modes, the trigger, the discs' flight, and tests of them at 50 and 60 ticks a second.
2. **Looks and assets:** the disc, glows, ribbon, smoke, sparks, blast and sounds, with this mod's own stand-ins for players without RAC3.
3. **In the game:** hits, targets, the gun in hand, settings, the mod's list of weapons.
4. **RAC3's unread numbers** replace the approximations once the laptop can be read.
5. **Playtest** by the owner, then corrections.

Not part of this plan: merging, releasing, framework changes.
