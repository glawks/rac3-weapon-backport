# Nitro Launcher backport analysis

RAC3's Nitro Launcher (item 119) lobs a charge a short way. V5 is the Nitro Eruptor. Sources: rac3-decomp at `47fb8494`, and the owner's own RAC3 data. All
numbers are in [the values](NITRO_LAUNCHER_RAC3_VALUES.md).

## Confirmed from the code

| Routine (NTSC-U) | What it does |
|---|---|
| `nitro_update`, `nitro_v5_update` (0x36E360, 0x3893E8) | the gun: target, throw, mark, ammo, rumble |
| `nitro_arc`, `throw_landing_find` | the throw, and where it lands |
| `nitro_charge_update` (0x361218) | flight, bounce, going off |
| `nitro_blast_update` (0x35E718) | the blast of V1 to V4: gathers, flashes, hurts while it grows |
| `nitro_acid_cloud_update` (0x39B6B8) | the cloud of V2 to V4 |
| `eruptor_blast_update` (0x38A7B8) | V5's blast, with 15 small shots |
| `enemy_bullet_update` | those shots, which enemies' guns use too |

- It fires over and over while the button is held, one charge every two seconds.
- It aims by itself at the enemy ahead, at every level. In first person, and with nobody ahead, the charge goes 12 ahead.
- The blast hurts each victim once. Its reach grows while it burns, so those further off are hit a little later.
- The acid does almost no damage by itself. From V3 on its bolts reach for enemies.
- The vendor's text calls it a good choice against vehicles. The code has no such bonus.

## Assumptions
- The code that hurts everybody within reach asks RAC3's collision. Here it goes by bounding spheres.
- The muzzle is worked out from the joints and not seen in the game.

## Open questions
- RAC3 gives this gun away. Where and for how much RAC2 mode sells it is Claude's proposal.
- Whether the damage of RAC2 mode suits its enemies.
