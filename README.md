# RAC3 Weapons

Weapons from Ratchet & Clank: Up Your Arsenal, rebuilt for Going Commando on
[OpenRAC](https://github.com/OpenRAC/OpenRAC) with the
[Custom Weapon Framework](https://github.com/glawks/custom-weapon-framework).

**In development.** The first weapon is the RY3NO, whose fifth level is the RYNOCIRATOR. So far it can be bought, held,
levelled up, saved and switched off, and it fires volleys of missiles that hit walls and
enemies. They home in on what is ahead, and at V5 they gather for one strike at every enemy around. V2 to V4 burn away what they kill, and V5 turns it to dust. It has RAC3's effects, sounds, guns and icon.

The second is the Rift Inducer, whose fifth level is the Rift Ripper. It can be bought, held, levelled up, saved and switched
off. Its shot opens a black hole that swallows crates and enemies whose health is within its power, as in RAC3. At
V5 it also strikes enemies nearby with purple bolts until they are weak enough. It has RAC3's effects, sounds, guns and icon.

The third is the Disc Blade Gun, whose fifth level is the Multi-Disc Gun. Its blades bounce off walls, from V3 on they go from
enemy to enemy, and at V5 they split. It has not been seen in the game yet.

The fourth is the Annihilator, whose fifth level is the Decimator. It fires fast rockets that fly straight. From V2 to V4 they
throw mines that bounce, go for enemies and go off beside them, and at V5 small rockets that home in. It has not been seen in the game yet.

The fifth is the Nitro Launcher, whose fifth level is the Nitro Eruptor. It lobs charges a short way, to the enemy ahead or
where a mark on the ground shows, and their blast is wide. From V2 to V4 it leaves an acid cloud, and at V5 it throws out small
shots all around. It has not been seen in the game yet.

- Needs Custom Weapon Framework 0.61.0 or later, which is not released yet: build it from that repository's branch `dev`.
  From 0.67.0 the icons are sharper, and from 0.68.0 (branch `claude/project-thread-tespan`) the weapons are on a page named
  "RaC3" on the Weapons screen, in the Quick Select editor and at the vendor.
- Each weapon has its own settings: on or off, and RAC2 (default) or RAC3 balance.
- No RAC3 file is included or needed. If Ratchet & Clank 3 is installed in OpenRAC too, the guns, the missiles, the mines, the charges, their
  glow, the black holes' pictures, the sounds, the icons and the vendor's texts are taken from it. Without it the Lancer is held and this mod's own
  pictures and sounds are used.

## Building

    python3 tools/fetch_sdk.py
    cmake -S . -B build -G Ninja && cmake --build build && ctest --test-dir build
    python3 .sdk/openrac-mod-sdk-*/tools/package_mod.py build/package/rac3_weapons -o dist

`-DORW_FRAMEWORK_DIR=<a checkout of custom-weapon-framework>` also tests against the framework's own registry. The
plans and findings are in [`docs/ry3no/`](docs/ry3no/RY3NO_IMPLEMENTATION_PLAN.md),
[`docs/rift_inducer/`](docs/rift_inducer/RIFT_INDUCER_IMPLEMENTATION_PLAN.md), [`docs/disc_blade/`](docs/disc_blade/DISC_BLADE_RESULTS.md),
[`docs/annihilator/`](docs/annihilator/ANNIHILATOR_RESULTS.md) and
[`docs/nitro_launcher/`](docs/nitro_launcher/NITRO_LAUNCHER_RESULTS.md).

`src/mod.cpp` finds the framework and runs the weapons. `src/shared/` is what they all use, and each weapon has its own
folder in `src/weapons/`, whose `play.hpp` is its side of the running game.
