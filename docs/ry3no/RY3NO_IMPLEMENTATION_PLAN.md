# RY3NO implementation plan and technical summary

Stage 0 is done, apart from collision on the untested discs: see [its results](RY3NO_STAGE0_RESULTS.md). Stage 1 is
built and works in RAC2: see [its results](RY3NO_STAGE1_RESULTS.md). Stage 2 is built and works in
RAC2, apart from V1's rate, which was not reported: see [its results](RY3NO_STAGE2_RESULTS.md). Stage 3 is built and works in RAC2: see [its results](RY3NO_STAGE3_RESULTS.md). Stage 4 is built
and works in RAC2: see [its results](RY3NO_STAGE4_RESULTS.md). Stage 5 is built and works in RAC2, with first person aim not reported:
see [its results](RY3NO_STAGE5_RESULTS.md). Evidence is in the framework's [architecture document](https://github.com/glawks/custom-weapon-framework/blob/63fef400bcb6c32482a62b8a34bf1f055d83698d/WEAPON_FRAMEWORK_ARCHITECTURE.md),
`RY3NO_BACKPORT_ANALYSIS.md` and `RY3NO_COMPATIBILITY_ASSESSMENT.md`. How these documents came here is in
[`docs/MIGRATION.md`](../MIGRATION.md).

Updated on 2026-12-22 for the owner's decisions (section 5). Work described for a later stage is planned, not built.

## 1. Technical summary

**How much of the framework is reusable?** Nearly all of it, unchanged: registration, ammo, XP, five levels,
saves, input, kill credit, vendor, HUD, menus and crate ammo. It has nothing for missiles, targeting or
effects, which is by design.

**What new functionality is required?** In the weapon: targeting with claims, simulated missiles, area damage,
effects and sound, the RYNOCIRATOR strike and RAC3 asset loading. In the framework: three small general
changes (F1 to F3), and possibly a per-level model (F4).

**How difficult is it?** Registration, ammo, upgrades and vendor: easy. Missiles, targeting and damage:
moderate, with a working pattern in blaster-example. Faithful effects and support on all three discs: hard.

**Biggest risks**
1. Speed: 64 missiles with a line test each cost about 0.08 ms a tick (Stage 0). Effects and splash are unmeasured.
2. Game function addresses on PAL and NTSC-U v2.00. The existing pattern is NTSC-U v1.01 only.
3. RAC2 mode needs its own balance. RAC3's values are now known, but suit RAC3's enemies.
4. The look of explosions and trails, with RAC2's limited effect calls.
5. Missiles following a reused moby slot after their target dies.

**Can RYNOCIRATOR be an upgrade of the same weapon?** Yes. RAC3 does exactly that (level 5 of item 151), and
the framework supports up to 8 levels. Only its displayed name needs a framework change.

**What first?** Stage 0: read the real values and settle the unknowns in game, before writing weapon code.

**Which framework improvements help future backports?** F1 (older mods keep working), F2 (a model from the
weapon mod's own folder) and F3 (names per level).

**Which RAC3 commit was investigated?** `47fb84943843a1c4fea0b561e1eefd39821703c0`, OpenRAC's current pin.

**How are the two RAC3 decomp locations related?** `git.openrac.dev/OpenRAC/rac3-decomp` is the main repository, where changes are
made, and `github.com/OpenRAC/rac3-decomp` describes itself as its read-only mirror. Checked on 2026-12-22:
both `master` branches are at `9b14e72dee944e3d9572b195343f296e87c4a5e9`, with the same 1434 commits. The main
repository also has work branches that the mirror lacks. OpenRAC pins a commit 2 behind that head, and the
RY3NO source files are identical in both.

**Where does the work happen?** On `rac3-backport` in this repository, created from `main` at
`dfe482f3ab96fb7831170af7f3671c2ae5f56d22`. The framework's own `rac3-backport` branch is kept unchanged as the
original record.

## 2. Structure

One mod, `rac3-weapons`, holds every RAC3 weapon. It reaches the framework only through its service. The mod id is
part of players' saved ammo and XP, so it must not change after the first release.

```
openrac-mod.json
CMakeLists.txt, sdk.lock, framework.lock
third_party/custom-weapon-framework/service.h     copy of the framework's MIT header
tools/                    lock check
src/
  mod.cpp                 load, find the framework, register each enabled weapon
  shared/                 missiles, targeting, area damage, effects, RAC3 assets, settings helpers
  weapons/ry3no/
    ry3no.cpp             V1 to V4
    rynocirator.cpp       V5
    balance_rac2.hpp      RAC2 adjustments (default)
    balance_rac3.hpp      authentic values, approximations marked
tests/
docs/
```

### Weapon independence

- Each weapon has its own enable setting, ammo, XP, level list and balance setting. A disabled weapon is not
  registered. The framework's code keeps saved progress for weapons that are not registered; this has not been
  tried in game.
- The RYNOCIRATOR is the RY3NO's V5, as in RAC3. The two share one enable setting, ammo pool, XP total and balance
  setting. V5 has its own values in both modes.
- A weapon may use `shared/`, never another weapon's folder, and `shared/` never uses a weapon. Each weapon is its
  own CMake target, and a test fails the build if an include crosses that line.
- If one weapon fails to register, it is logged and skipped. The others still load.

### Balance modes

- **RAC2 mode is the default:** values adjusted for RAC2, each with its reason.
- **RAC3 mode is the alternative:** original behaviour and values as accurately as possible.
- Both run the same code with values from separate files. A difference that cannot be a number becomes a named
  switch in both files and is documented separately.
- Every value is labelled authentic, approximate (with the reason) or RAC2-adjusted. None is invented.
- The choice is saved by OpenRAC as a mod setting. The whole mode changes at the next game start, because the
  framework fixes ammo caps, XP steps and fire rate at registration.
- Both modes share one XP total. If their XP steps differ, the shown level can change after switching, and
  ammo above the new cap is cut to the cap.

### Assets

RAC3 models are read from the player's own prepared data. They are optional, and none are shipped. Findings and
fallbacks are in the assessment, section 4.

### Framework dependency

- At run time the manifest requires `custom-weapon-framework` `>=0.58.0`. The framework is never compiled in.
- To build, only the copied `service.h` is needed. `framework.lock` records its version, commit, SHA-256 and
  service version. Every build fails unless the header, the lock and the manifest's minimum agree.
- The mod accepts only service version 1 and checks the service table's size. If the framework is not suitable,
  the mod stops itself with a clear message, or turns off just the feature that is missing.
- Automated builds test the pinned version and the newest release that still offers service version 1.
- The oldest framework version whose weapon descriptions should stay supported is 0.57.0. F1 is needed for that.

## 3. Stages

The order differs from the suggested one in two places. A data and probe stage comes first, because later
choices depend on it. Collision and damage come **before** homing, so that each later stage can be tested
against real enemies.

Every stage ends with a build, the host tests, a report of branch and commit, and an in-game check by the owner. A
feature is only called working after that check.

| Stage | Work | May modify | Done when |
|---|---|---|---|
| **0. Data and probes** | Read RAC3 row 151 values from the owner's prepared data. Find the RY3NO models. Verify `CollLine` on each disc. Time 16 to 48 test missiles | a probe folder in this repository, never released | values and answers written into the docs |
| **1. Registration** | The mod package, lock check, settings, five levels, ammo caps in both modes | manifest, build files, `src/mod.cpp`, `src/weapons/ry3no/` | weapon can be given, held, disabled, saved, reloaded |
| **2. Firing and ammo** | Trigger, rate per level, 1 ammo per volley, dry fire | `ry3no.cpp`, balance files | counts correct at 50 and 60 Hz |
| **3. Missiles** | RAC2's firing pose on all discs, then a volley of 8 or 16, flight, corkscrew, delay, life, simple prop | `shared/` missiles and effects | host tests pass; the gun stays aimed in a jump; missiles seen in game |
| **4. Collision and damage** | Line hits, direct damage, splash, kill credit | `shared/` game calls and missiles | enemies and walls hit; XP goes to RY3NO |
| **5. Targeting and homing** | Cone, sight check, claims, 5-unit pull, markers | `shared/` targeting and missiles | volleys spread over several enemies |
| **6. XP and upgrades** | Thresholds, V1 to V4 differences, both balance modes | balance files | V1 to V4 reached by play in each mode |
| **7. RYNOCIRATOR** | Rally point, spiral, strike, flash; its name once F3 is available | `rynocirator.cpp` | V5 shows its attack, and its name with F3 |
| **8. Visuals and audio** | Gun model (needs F2), trails, explosions, sounds; F4 if needed; fallbacks | `shared/` effects and assets | the owner approves the look, with and without RAC3 data |
| **9. Vendor and HUD** | Price, planet, icon, picture, preview, crate ammo | descriptor, assets | bought and refilled in game |
| **10. Compatibility** | Three discs, both balance modes, pinned and newest framework, blaster-example alongside, saves without the mod, long session | fixes only | full checklist passed |

Stages run one after another, since most of them touch `ry3no.cpp` or the shared missile code. Stages 8 and 9 could
overlap if their files are kept apart.

## 4. Framework rules during the work

- Framework changes F1 to F3 (and F4 if needed) are made in the framework's repository. Each gets its own branch from
  its `main`, a host test and separate approval. None is authorised yet, and stages 0 to 6 do not wait for them.
- F1 comes first, because any new field breaks weapon mods already released.
- The framework gets no RAC3 name, id, value or data access.
- Missile and targeting code stays in `shared/` here until a weapon outside this repository needs it.

## 5. Decisions by the owner, 2026-12-22

1. **Location:** this separate repository. The framework stays general purpose.
2. **Missiles:** simulated by the mod, as close to RAC3 as reasonably possible.
3. **Balance:** two modes, with RAC2 as the default and RAC3 as the alternative.
4. **Assets:** read from the player's own RAC3 data, optional, with fallbacks. None are shipped.
5. **Packaging:** one combined mod, with independent weapons.

## 6. Open questions

- Line collision on PAL and on the NTSC-U version not yet tested.
- How to draw the guns' glowing parts, which a prop shows dark.
- Whether the mod's folder can be written to on Android.
- Whether the Lancer's hand pose suits the RY3NO.
- Whether RAC3 mode should have no crate ammo, as in RAC3. That needs a general framework change: a weapon can only set
  1 round or more today.
- Whether the normal hit kind breaks crates and other breakables.
- A route for RAC3's own sounds that ships no game asset was not found. RAC2 sounds are the fallback.
