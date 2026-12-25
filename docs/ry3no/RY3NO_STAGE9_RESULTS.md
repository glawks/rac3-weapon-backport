# RY3NO Stage 9 results

`rac3-weapons` 0.10.0: vendors sell the RY3NO, it has RAC3's icon and a picture on the Weapons screen, and V5 is called RYNOCIRATOR.
It needs framework 0.60.0, which is **not released**: commit 62e72a7 on the framework's branch `claude/project-thread-hcpq3o`.

## The vendor

| | RAC2 mode (default) | RAC3 mode |
|---|---|---|
| Price | 1,000,000 bolts. RAC2-adjusted: the RYNO II's | 3,000,000. Authentic: the weapon table's row 151, +0x7C |
| One round | 400 bolts. RAC2-adjusted: a volley is eight missiles, and a RYNO II rocket costs 50 | 1,000. Authentic, +0x84 |
| Sold from (since framework 0.66.2 also from any later planet of the story) | the first visit to Barlow (4), where RAC2 sells the RYNO II. RAC2-adjusted | the first visit to Yeedil (20). **Approximation**, see below |
| A crate pickup | 1 round, as before | 1 round, as before (RAC3 gives none) |

The RYNO II's values are from the Ratchet & Clank wiki, not from the game's data.

- **RAC3 sells it in challenge mode only.** Its unlock table has -2 for item 151, which no planet matches, and `func_L01_00419C18` lets
  everything through once `func_L01_0041A4F0` says it is challenge mode. The framework can only ask whether a planet was visited, so
  RAC3 mode takes RAC2's last planet. **Open:** whether RAC2 keeps its visited planets into challenge mode.
- **Description:** RAC3's own for V1 (text 2772), read from the player's disc. It is used only when text 192 of that disc is "RY3NO" and all its letters
  are ones the framework takes. Otherwise the mod's own. RAC3 has another for each level; the framework has one a weapon.
- **Preview:** V1's gun, with the turn that was found in RAC2 for RAC1's Blaster, whose model has its barrel and top the same way. Without RAC3's data, the Lancer.

## Pictures

| | With RAC3's data | Without |
|---|---|---|
| Icon | RAC3's (id 60012), decoded from level 1's HUD data | our own, three missiles (`tools/make_icons.py`) |
| Weapons screen | V1's gun, drawn once by the mod from RAC3's model (`src/shared/picture.cpp`); each level's own since [Stage 10](RY3NO_STAGE10_RESULTS.md). RAC3 has a picture of its own there, where the spikes look dark (the owner's picture of RAC3's menu). It was not looked for in the data | our own, three missiles |

All that is made is kept in the mod's `rac3/` folder on the player's computer. Nothing of RAC3 is in the package.

## The name

Framework 0.60.0 (F3) adds `level_name` to a weapon's description: the HUD, wheel, Weapons screen, vendor and pickup messages show the current
level's. The weapon's id, and so its saves, stay the same. V2 to V4 are called RY3NO; RAC3 adds "V2" to "V4" to their names, which is easy to add too.

## Missiles that left his hand

From V2 on each missile waits up to half a second. Those waited at the gun's origin, which is Ratchet's hand, and left from there. RAC3's
`func_L01_003DD0F8` does the same (`m->pos = w->owner->pos`). The owner reported it as wrong, so they now wait at the muzzle: **a deliberate difference
from RAC3's code**.

## Checks

| Check | Result |
|---|---|
| Framework: build for Linux and Windows, 3 of 3 host tests, among them names at a level-up and descriptions from 0.59.0 | pass |
| Mod: build for Linux and Windows, 10 of 10 host tests | pass |
| The icon from the owner's RAC3 against an independent decode | equal |
| Mod and framework together in a stand-in host, three discs, both modes: icon, picture, preview model and five guns taken | pass |
| The mod alone in a stand-in host, three discs, and without RAC3's data | pass |
| In a stand-in host, V2's waiting missiles start at the muzzle | pass |
| In RAC2 (NTSC-U, the owner's pictures and reports): V2's missiles leave the barrel; icon; RAC3 mode's prices, description and upright preview; buying the gun and ammo; the Weapons screen; the name at V5 | works |
| In RAC2: RAC2 mode's prices, the name in the vendor and pickup messages at V5, play without RAC3's data | **not reported yet** |
