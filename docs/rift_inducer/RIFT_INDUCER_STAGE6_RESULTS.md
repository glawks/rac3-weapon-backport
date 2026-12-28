# Rift Inducer Stage 6 results

`rac3-weapons` 0.20.0: vendors sell the Rift Inducer, it has RAC3's icon, vendor text, preview and Weapons screen pictures, and the two
balance modes differ. Not run in RAC2 yet. Framework 0.61.0, unchanged.

## The vendor

| | RAC2 mode (default) | RAC3 mode |
|---|---|---|
| Price | 120,000 bolts. RAC2-adjusted: two thirds of RAC3's, as RAC2's Bouncer (100,000) is of RAC3's (150,000). RAC2's Hoverbomb Gun costs the same | 180,000. Authentic, weapon table row 95, +0x7C |
| One round | 100 bolts, RAC3's own. The Bouncer and Plasma Coil cost the same a round in both games | 100. Authentic, +0x84 |
| Sold from (since framework 0.66.2 also from any later planet of the story) | the first visit to Todano (12), where RAC2 sells the Hoverbomb Gun. RAC2-adjusted | the first visit to Boldan (13). **Approximation**: RAC3 sells it from Holostar Studios, its level 13 |
| A crate pickup | 1 round. RAC3's own | 1 round. Authentic, +0x88 |

The other weapons' prices, and where each game sells what, are from the Ratchet & Clank wiki
([RAC2](https://ratchetandclank.fandom.com/wiki/Going_Commando_vendors), [RAC3](https://ratchetandclank.fandom.com/wiki/Up_Your_Arsenal_vendors)),
not from the games' data. RAC3's price of 1,000 a round at vendor kind 4 (+0x86) is not used.

## Balance

| | V1 | V2 | V3 | V4 | V5 |
|---|---|---|---|---|---|
| RAC3 mode: a hole takes enemies with up to this health. Authentic | 50 | 65 | 75 | 85 | 100 |
| RAC2 mode: the same. RAC2-adjusted | 17 | 22 | 25 | 28 | 33 |
| Both: kills to get there, at the 62 units a kill gave in the owner's log | - | 41 | 124 | 330 | 640 |

- **RAC2 mode's damage** is a third of RAC3's, as the RY3NO's is. That third makes a RY3NO missile do the 100 of RAC2's own RYNO II.
  **It is provisional:** nothing at hand says what health RAC2's enemies have. The decompiled code reads it from each level's data. V5's bolts do a tenth of it, 3.3.
- **So the mod now logs it.** The first time a hole is near a kind of enemy, on each level: `Rift Inducer balance: level 4, enemy class 2638 has … health, … left;
  a hole takes up to 17`. With these lines the numbers can be set by RAC2's own enemies.
- **XP:** the thresholds are RAC3's own (800, 2,400, 6,400, 12,400 points) in both modes. A kill counts 10 times, as for the RY3NO in RAC2 mode.
  Without that V2 would be about 410 kills away.
- Ammo (8 to 12) and everything the holes do are the same in both.

## Pictures and text

| | With RAC3's data | Without |
|---|---|---|
| Icon | RAC3's, id 60078 | our own black hole (`tools/make_icons.py`) |
| Weapons screen | each upgrade level's gun, drawn once by the mod from RAC3's model | our own black hole |
| Vendor's preview | V1's gun, turned as the RY3NO's is. **Assumed** to stand upright, as RAC3's guns share their axes | the Lancer |
| Vendor's text | RAC3's for V1 (text 2770), when text 193 of that disc is "Rift Inducer" and its letters are ones the framework takes | our own |

- RAC3 has another text for each upgrade level, and the framework has one a weapon.
- What is made from RAC3's data is now in `rac3/rift-inducer-3/` in the mod's folder.

## Checks

| Check | Result |
|---|---|
| Build for Linux and Windows x86-64 | pass |
| All 15 host tests, with both modes' prices, planets, damage and pictures; the framework's own registry takes both | pass |
| Stand-in host, 3 discs, both modes: registered; an enemy of 45 health is swallowed at V1 in RAC3 mode and not in RAC2 mode; health is logged once a kind | pass |
| The RY3NO in the stand-in host, Rift Inducer off, 3 discs: the same calls as before the Rift Inducer | pass |
| RAC3's real icon, text and guns, on the owner's laptop on 2026-12-24 | [pass](RIFT_INDUCER_RAC3_CHECK.md): all read. Nobody has looked at the icon or the guns' pictures yet |
| In RAC2 | **not run** |

## To look at in RAC2

- A vendor sells it after a visit to Todano (RAC2 mode) or Boldan (RAC3 mode), and sells its ammo.
- Its icon on the wheel and HUD, the preview, the text, and the picture of each upgrade level on the Weapons screen.
- Which enemies are swallowed from V1 on. The log lines starting with "Rift Inducer balance" settle the rest.
