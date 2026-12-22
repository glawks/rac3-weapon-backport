# RAC3 Weapons

Weapons from Ratchet & Clank: Up Your Arsenal, rebuilt for Going Commando on
[OpenRAC](https://github.com/OpenRAC/OpenRAC) with the
[Custom Weapon Framework](https://github.com/glawks/custom-weapon-framework).

**In development.** The first weapon is the RY3NO, whose fifth level is the RYNOCIRATOR. So far it can be given, held,
levelled up, saved and switched off, and it fires volleys of missiles that hit walls and
enemies. They home in on what is ahead, and at V5 they gather for one strike at every enemy around. It has RAC3's effects and sounds, and still the Lancer's model and icon.

- Needs Custom Weapon Framework 0.58.0 or later.
- Each weapon has its own settings: on or off, and RAC2 (default) or RAC3 balance.
- No RAC3 file is included or needed. If Ratchet & Clank 3 is installed in OpenRAC too, the missiles, their glow and the
  sounds are taken from it.

## Building

    python3 tools/fetch_sdk.py
    cmake -S . -B build -G Ninja && cmake --build build && ctest --test-dir build
    python3 .sdk/openrac-mod-sdk-*/tools/package_mod.py build/package/rac3_weapons -o dist

`-DORW_FRAMEWORK_DIR=<a checkout of custom-weapon-framework>` also tests against the framework's own registry. The
plan and findings are in [`docs/ry3no/`](docs/ry3no/RY3NO_IMPLEMENTATION_PLAN.md).
