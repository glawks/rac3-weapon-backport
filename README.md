# RAC3 Weapons

Weapons from Ratchet & Clank: Up Your Arsenal, rebuilt for Going Commando on
[OpenRAC](https://github.com/OpenRAC/OpenRAC) with the
[Custom Weapon Framework](https://github.com/glawks/custom-weapon-framework).

**In development: this is a test version.** Back up your saves before you use it.

## Installing

1. In OpenRAC's launcher, open **Mods**, choose **Add from a link** and paste
   `https://github.com/glawks/custom-weapon-framework`. Install version 0.68.0 or later.
2. Do the same with `https://github.com/glawks/rac3-weapon-backport`.
3. Turn both on and start Going Commando. The vendors sell the weapons.

What to look at, and what is not tried yet, is on the [release's page](https://github.com/glawks/rac3-weapon-backport/releases).
Please report problems as [issues](https://github.com/glawks/rac3-weapon-backport/issues), with your disc (PAL, NTSC-U or NTSC-U v2.00),
the weapon and its level, and OpenRAC's log or crash report.

## The weapons

The first weapon is the RY3NO, whose fifth level is the RYNOCIRATOR. So far it can be bought, held,
levelled up, saved and switched off, and it fires volleys of missiles that hit walls and
enemies. They home in on what is ahead, and at V5 they gather for one strike at every enemy around. V2 to V4 burn away what they kill, and V5 turns it to dust. It has RAC3's effects, sounds, guns and icon.

The second is the Rift Inducer, whose fifth level is the Rift Ripper. It can be bought, held, levelled up, saved and switched
off. Its shot opens a black hole that swallows crates and enemies whose health is within its power, as in RAC3. At
V5 it also strikes enemies nearby with purple bolts until they are weak enough. It has RAC3's effects, sounds, guns and icon.

The third is the Disc Blade Gun, whose fifth level is the Multi-Disc Gun. Its blades bounce off walls, from V3 on they go from
enemy to enemy, and at V5 they split. In the game, only V1's throw is confirmed so far.

The fourth is the Annihilator, whose fifth level is the Decimator. It fires fast rockets that fly straight. From V2 to V4 they
throw mines that bounce, go for enemies and go off beside them, and at V5 small rockets that home in. It has been fired in the game, but its newest fixes have not been seen there yet.

The fifth is the Nitro Launcher, whose fifth level is the Nitro Eruptor. It lobs charges a short way, to the enemy ahead or
where a mark on the ground shows, and their blast is wide. From V2 to V4 it leaves an acid cloud, and at V5 it throws out small
shots all around. It has been tried in the game.

The sixth is the Spitting Hydra, whose fifth level is the Tempest. Hold fire and it takes hold of enemies ahead one by one, three at
V1 and seven at V5. Let go and lightning strikes all of them. It is new and has not been seen in the game yet.

The seventh is the Shock Blaster, whose fifth level is the Shock Cannon. It is a shotgun that throws enemies back. From V2 on, hold fire and
let go for a charged shot, which at V5 is a beam through walls. At V4 and V5 lightning jumps between enemies. It is new and has not been seen in the game yet.

The eighth is the N60 Storm, whose fifth level is the N90 Hurricane. It is a machine gun: hold fire. From V2 on its bullets bounce off walls
until they meet an enemy, from V4 on lightning jumps between enemies, and at V5 the bullets home in. It is new and has not been seen in the game yet.

The ninth is the Infector, whose fifth level is the Infecto-Bomb. Its blobs bounce to an enemy and infect it, and infected enemies attack each other.
V5 throws a bomb that infects everyone near it. It is new and has not been seen in the game yet.

The tenth is the Plasma Whip, whose fifth level is the Quantum Whip. Fire swings it up to three times in a row, fire in the air slams it down, and
fire with R1 held throws it. It strikes every enemy it touches. From V4 on a slam sends a shock wave along the ground, and V5's swings send
out waves that fly on through walls. It is new and has not been seen in the game yet.

The eleventh is the Suck Cannon, whose fifth level is the Vortex Cannon. Hold fire and it sucks in small enemies and crates. Let go, and each
press shoots one of them out again. What is inside is its only ammo: it starts empty, and is empty again in each new level. V5 shoots comets
that blow up. It is new and has not been seen in the game yet.

The twelfth is the Agents of Doom, whose fifth level is the Agents of Dread. Fire throws a pod. Where it lands four little robots come out,
follow you, run at enemies and blow up. From V2 on they shoot too. From V4 on a throw first fills four places beside you with one each, where
they hover and shoot, and V5's fire rockets. Up to eight can be out at once. It is new and has not been seen in the game yet.

The thirteenth is the Flux Rifle, whose fifth level is the Splitter Rifle. It fires one strong shot a second. In first person you look through its
scope, where R1 zooms in and R2 out, twice as far from V3 on, and a red mark blinks on an enemy. Scoped shots hit harder and from V2 on go through
the first enemy. From V4 on shots explode. It is new and has not been seen in the game yet.

The fourteenth is the Holo Shield Glove, whose fifth level is the Ultrashield Launcher. It throws up to four shields that stop enemies' shots and let
yours through. From V2 they give you health while you are hurt, and later they strike back at whoever hits them. It is new
and has not been seen in the game yet.

The fifteenth is the Qwack-O-Ray, whose fifth level is the Qwack-O-Blitzer. Hold its ray on an enemy until the bar at the right is empty, and the
enemy turns into a duck. It needs no ammo. From V2 on the ducks lay eggs that blow up, V4's run at enemies and blow up themselves, and V5 has one
burning duck that flies beside you and attacks. Bosses cannot be turned. It is new and has not been seen in the game yet.

- Needs the Custom Weapon Framework. Use [0.68.0](https://github.com/glawks/custom-weapon-framework/releases) or later: it puts the weapons
  on a page named "RaC3" on the Weapons screen, in the Quick Select editor and at the vendor.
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
[`docs/annihilator/`](docs/annihilator/ANNIHILATOR_RESULTS.md), [`docs/nitro_launcher/`](docs/nitro_launcher/NITRO_LAUNCHER_RESULTS.md),
[`docs/spitting_hydra/`](docs/spitting_hydra/SPITTING_HYDRA_RESULTS.md), [`docs/shock_blaster/`](docs/shock_blaster/SHOCK_BLASTER_RESULTS.md),
[`docs/n60_storm/`](docs/n60_storm/N60_STORM_RESULTS.md), [`docs/infector/`](docs/infector/INFECTOR_RESULTS.md),
[`docs/plasma_whip/`](docs/plasma_whip/PLASMA_WHIP_RESULTS.md), [`docs/suck_cannon/`](docs/suck_cannon/SUCK_CANNON_RESULTS.md),
[`docs/agents_of_doom/`](docs/agents_of_doom/AGENTS_OF_DOOM_RESULTS.md), [`docs/flux_rifle/`](docs/flux_rifle/FLUX_RIFLE_RESULTS.md),
[`docs/holo_shield/`](docs/holo_shield/HOLO_SHIELD_RESULTS.md) and [`docs/qwack_o_ray/`](docs/qwack_o_ray/QWACK_O_RAY_RESULTS.md).

`src/mod.cpp` finds the framework and runs the weapons. `src/shared/` is what they all use, and each weapon has its own
folder in `src/weapons/`, whose `play.hpp` is its side of the running game.

A release is made by a commit on `main` named `release: publish vX.Y.Z`, with that version in `openrac-mod.json` and `src/mod.cpp` and notes in
`docs/releases/vX.Y.Z.md`. The Windows and macOS builds use [`tools/zig.cmake`](tools/zig.cmake).
