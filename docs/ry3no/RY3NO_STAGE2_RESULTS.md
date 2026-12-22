# RY3NO Stage 2 results

`rac3-weapons` 0.2.1: the fire button fires volleys and uses ammo. There are no missiles, sounds or effects yet, so only
the ammo count shows it. The framework is 0.58.0, unchanged. The owner's
first run in RAC2 found that 0.2.0 fired while hanging from a ledge. **0.2.1 fixes that and has not been run yet.**

## Behaviour

| | V1 | V2 to V5 | Source |
|---|---|---|---|
| Seconds between volleys | 1.0 | 1.3 | authentic: `1 / shots_per_second`, times 1.3 from V2 (`ryno_update`) |
| Ammo for a volley | 1 | 1 | authentic: `ryno_update` takes 1 after all missiles are made |

- Both balance modes use these values.
- Holding the button keeps firing. Letting go and pressing again does not beat the wait.
- **It fires only when RAC2's own guns may.** They all test two fields of the hero: a "no firing" flag (+0x22BC), which
  his ledge states (0x17 to 0x1A) and others set, and 23 ticks since the gun was drawn (+0x1240). RAC3 has the same flag
  (`no_firing`, +0x25ED), which 0.2.0 missed. The mod only reads them.
- With no ammo nothing happens. Ammo picked up with the button down fires at once, as in RAC3.
- The mod counts the time itself, because it changes with the level and the framework has one fixed cooldown. The framework
  still decides whether a shot is allowed and takes the ammo.

## Differences from RAC3

- The wait after drawing is RAC2's 23 ticks, not RAC3's 19.
- RAC3 also waits 33 ticks when the hero enters his ready stance. RAC2's RYNO II does the same with 40. That stance is not
  set up here, so neither is the wait.
- **No firing pose.** Firing in a jump leaves the hero in his plain flip. RAC2's guns call
  `start_equipped_item_animation` (`func_L00_002AF568`) at each shot, which holds the gun arm in its firing pose over any
  other move, and `cancel_hero_item_animation` (`func_L00_002AF7D0`) when the button is let go. RAC3's `ryno_update` makes
  the matching calls. The framework hides the button from the stock gun, so nothing makes them here. This is planned for
  the start of Stage 3, because the missiles need a gun that points the right way.
- RAC3 plays a sound when the gun is empty. Sounds are Stage 8.

## Checks

| Check | Result |
|---|---|
| Build for Linux and Windows x86-64 | pass |
| Held down until empty, at 50 and 60 ticks a second, all five levels, both modes: one round a volley, exact spacing | pass |
| Tapping, letting go, and ammo arriving with the button down | pass |
| No shot while the hero may not fire, and the hero's address and fields on each disc | pass, with made-up memory |
| One round a shot down to none in the framework's own registry code | pass |
| In RAC2, 0.2.0: fires while hanging from a ledge | **fail**, fixed in 0.2.1 |
| In RAC2: one round about every 1.3 seconds at V5, by eye | pass |
| In RAC2: nothing visible happens at 0 ammo and the gun stays in hand | pass |
| In RAC2: V1's rate in RAC3 mode | **open**: the owner still saw the top level in RAC3 mode. A test with the framework's registry gives V1 for the XP that RAC2 mode's four steps add (448,000 units) |
| In RAC2, 0.2.1: no shot while hanging from a ledge | **not reported** |
