# RY3NO Stage 2 results

`rac3-weapons` 0.2.0: the fire button fires volleys and uses ammo. There are no missiles, sounds or effects yet, so only
the ammo count shows it. The framework is 0.58.0, unchanged. **It has not been run in RAC2 yet.**

## Behaviour

| | V1 | V2 to V5 | Source |
|---|---|---|---|
| Seconds between volleys | 1.0 | 1.3 | authentic: `1 / shots_per_second`, times 1.3 from V2 (`ryno_update`) |
| Ammo for a volley | 1 | 1 | authentic: `ryno_update` takes 1 after all missiles are made |

- Both balance modes use these values.
- Holding the button keeps firing. Letting go and pressing again does not beat the wait.
- With no ammo nothing happens. Ammo picked up with the button down fires at once, as in RAC3.
- The mod counts the time itself, because it changes with the level and the framework has one fixed cooldown. The framework
  still decides whether a shot is allowed and takes the ammo.

## Differences from RAC3

- RAC3 waits 19 ticks after the gun is drawn, and 33 ticks in its ready stance. Neither is copied. The framework does not
  tell a weapon when it was drawn, and RAC2's matching hero state has not been checked.
- RAC3 plays a sound when the gun is empty. Sounds are Stage 8.
- Whether RAC2 lets the hero fire at moments when he should not, such as on a ledge, is not checked.

## Checks

| Check | Result |
|---|---|
| Build for Linux and Windows x86-64 | pass |
| Held down until empty, at 50 and 60 ticks a second, all five levels, both modes: one round a volley, exact spacing | pass |
| Tapping, letting go, and ammo arriving with the button down | pass |
| One round a shot down to none in the framework's own registry code | pass |
| In RAC2 | **to do** |
