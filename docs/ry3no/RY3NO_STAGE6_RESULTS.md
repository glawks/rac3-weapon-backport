# RY3NO Stage 6 results

`rac3-weapons` 0.6.2: the first person ready delay, RAC2 mode's own damage, and more XP per kill in both modes. The
framework is 0.58.0, unchanged. Built and host tested; in RAC2, only RAC3 mode's XP has been reported on.

## Ready delay: matched

While the hero aims in first person (his state 0x1D), the first shot waits. Leaving first person starts the wait over.
There is none outside it.

| | 60 Hz (NTSC) | 50 Hz (PAL) |
|---|---|---|
| RAC3, `ryno_update` | 40 ticks | 33 ticks |
| RAC2, `UpdateLockOnWeapon` (the RYNO II) | 40 ticks | 33 ticks |
| This mod | 40 ticks | 33 ticks |

Authentic: two thirds of a second in both games. The Stage 2 note that RAC3 waits 33 ticks and RAC2 40 compared a PAL
build with an NTSC one. The mod counts by itself and does not use the hero's counter (+0x2534), which the borrowed Lancer runs.

## Target lock: RAC3's RY3NO has none

`ryno_update` sends all missiles to the hero's locked target when he has one, but the lock itself is a weapon mod.
`hero_lock_on` (`func_L01_00507380`) clears it on every tick unless the held item has bit 0x20 in `D_00142A60`. RAC3 sets that bit
in the update of each gun that has the lock, by item number (0x10, 0x11, 0x13, 0x27, 0x2F, 0x3F, 0x5F and 0x77). No
code found in the decompilation sets it for the RY3NO, item 0x97. RAC2 works the same way (`UpdateHeroHeldTarget`, bits in
`D_001A7A80`), for the Lock-On Mod.

So leaving the lock out **is** the 1:1 behaviour, and nothing was added. This was read in the code, not tried in RAC3.

## The Lancer's extra mark (0.6.1)

The owner saw the Lancer's own mark next to the RY3NO's. While the RY3NO is in hand, the mod now holds the Lancer's search
timer above 0 and clears its target, so it finds and marks none. In first person the Lancer also draws a ring in the
middle of the screen, which RAC3's RY3NO does not draw itself. That one stays until the RY3NO has its own gun.

## Balance

| | V1 | V2 | V3 | V4 | V5 |
|---|---|---|---|---|---|
| RAC3 mode, damage a missile | 300, splash 30 | 350 | 400 | 450 | 500 |
| RAC2 mode, damage a missile | 100, splash 10 | 117 | 133 | 150 | 167 |

- **RAC3 mode** is authentic and unchanged.
- **RAC2 mode** is RAC2-adjusted: a third of RAC3's, rounded. V1 then does the 100 a rocket that the game's own table gives
  the RYNO II (owner's log). A volley is still 8 or 16 missiles.

## XP

RAC3's thresholds suit RAC3's enemies. The owner's log shows RAC2 kills worth 62 units each, a unit being 1/32 point. In RAC3
mode a kill now counts 100 times (`xp_scale`, RAC2-adjusted, the framework's most). RAC3's own thresholds stay.

| Kills of 62 units to reach | V2 | V3 | V4 | V5 |
|---|---|---|---|---|
| RAC3 mode before | 10,300 | 25,800 | 46,500 | 72,300 |
| RAC3 mode now | 104 | 259 | 465 | 723 |
| RAC2 mode before | 1,030 | 2,580 | 4,650 | 7,230 |
| RAC2 mode from 0.6.2 | 104 | 259 | 465 | 723 |

Tougher enemies are worth more, so real numbers should be lower. The owner tried RAC3 mode in RAC2 and says the XP feels
better, and then chose the same pace for RAC2 mode: its thresholds are a tenth of RAC3's, so a kill there counts 10 times.

## Checks

| Check | Result |
|---|---|
| Build for Linux and Windows x86-64 | pass |
| Delay of 40 and 33 ticks, started over after leaving first person, none outside it | pass |
| Damage and splash of every level in both modes, and the XP scale | pass |
| The built mod in a stand-in host on all three discs | pass |
| The built mod with the real framework 0.58.0 in a stand-in host, three discs, both modes | pass: accepted |
| In RAC2: RAC3 mode's XP | feels better to the owner |
| In RAC2: the delay, RAC2 mode's damage and XP, one ring per target | **not reported yet** |
