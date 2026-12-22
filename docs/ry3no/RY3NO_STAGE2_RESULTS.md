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
| In RAC2, 0.2.1 | **to do** |
