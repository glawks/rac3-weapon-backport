# RY3NO Stage 1 results

The mod `rac3-weapons` 0.1.0 registers the RY3NO with the framework (0.58.0, unchanged). It does not fire. The
owner ran it in RAC2 on 2026-12-22.

## Values

| | RAC2 mode (default) | RAC3 mode |
|---|---|---|
| Max ammo, V1 to V5 | 25, 30, 35, 40, 50: RAC3's own, not tuned | 25, 30, 35, 40, 50: authentic |
| Starting ammo | 25: RAC3's own, not tuned | 25: authentic |
| XP points to V2, V3, V4, V5 | 2,000, 5,000, 9,000, 14,000: RAC2-adjusted, provisional | 20,000, 50,000, 90,000, 140,000: authentic |
| Seconds between shots | see [Stage 2](RY3NO_STAGE2_RESULTS.md) | see [Stage 2](RY3NO_STAGE2_RESULTS.md) |
| Rounds from a crate | 1: RAC2-adjusted | 1: approximation, RAC3 gives 0 |

- **XP in RAC2 mode** is a tenth of RAC3's. The framework's test logs show RAC2 kills worth 48 to 143 units, or 1.5 to 4.5
  points, so RAC3's first step would take several thousand such kills. The tenth is a starting guess for Stage 6.
- **Crate ammo in RAC3 mode** cannot be 0. The framework reads 0 as an eighth of the cap and has no way to leave a weapon
  out of its crates. The player can turn off all custom crate ammo in the framework's own settings.
- **Changing mode** keeps the XP total. A V2 earned in RAC3 mode shows as V5 in RAC2 mode, and is V2 again on return.

## Not there yet

No price, so vendors do not sell it. The name stays RY3NO at V5 (F3). It shows the Lancer's model and icon.

## Checks

| Check | Result |
|---|---|
| Build for Linux and Windows x86-64 | pass |
| What the mod tells the framework, in both modes | pass |
| Levels, caps, refill, save and load, changing mode, switched off and on, in the framework's own registry code | pass |
| The built framework 0.58.0 and this mod together in a stand-in host: registers and can be given in both modes | pass |
| Same host: switched off, framework missing, other service version | no weapon added, with a clear log line |
| The build stops if the header, `framework.lock` or the manifest disagree | pass |
| The test fails if shared code uses a weapon, or one weapon uses another | pass |
| In RAC2: held with the Lancer's look, and the fire button does nothing | pass |
| In RAC2: ammo goes to 30, 35, 40 and 50 as it levels up | pass |
| In RAC2: comes back with 50 ammo after saving and loading | pass |
| In RAC2: gone when loaded with the mod off, back when it is on again | pass |
| In RAC2: RAC3 balance mode, after a restart | pass |
| In RAC2: the other discs | **not reported** |

The stand-in host is a scratch program and is not in the repository.
