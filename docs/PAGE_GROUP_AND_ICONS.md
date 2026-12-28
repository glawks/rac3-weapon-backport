# A page for RAC3's weapons, and sharper icons

`rac3-weapons` 0.22.0. Built against framework 0.68.0 (commit 2b24d6a, its pull request 10, neither merged nor released). It still runs on 0.61.0
and later. **Not run in RAC2 yet.**

## Changed

- **Page group.** Both weapons give the framework the page group "RaC3" (`src/shared/page_group.hpp`). From framework 0.68.0 on they
  share a page on the Weapons screen, in the Quick Select editor and at the vendor, also with other mods' weapons of that group.
- **Our own icons**, for players without RAC3, are 256 by 256 instead of 32 by 32 (`tools/make_icons.py`).
- **The size check of the framework's table** (`kTableBytes` in `src/mod.cpp`) asks for what 0.61.0 has. The new `service.h` describes a
  longer table, and asking for its whole size would have refused every framework before 0.63.0.
- **`framework.lock`** has a `minimum` beside the version it is built against, and the build checks the manifest against that.

## RAC3's icons

`Rac3Level::icon` writes them at the size RAC3 stores them, 32 by 32 for both weapons (the owner's logs). They have no more detail to give.
Framework 0.67.0 keeps their outline at 32 by 32 instead of 16 by 16. It enlarges their colours to 256 by 256 without smoothing.

## Checks

| Check | Result |
|---|---|
| All tests, with framework 0.68.0's own page and registry code: both weapons on one page named "RaC3", another mod's on another page | pass |
| The registry test with framework 0.61.0 | pass |
| A stand-in framework with 0.61.0's shorter table, and one with 0.68.0's: both weapons added, the same calls as 0.21.0 | pass |
| About 4 minutes of simulated play on each of the three discs | pass |
