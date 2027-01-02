#!/usr/bin/env python3
"""Writes our own sounds into assets/, for players without RAC3: plain filtered noise and tones."""
import array
import math
import random
import sys
import wave
from pathlib import Path

ASSETS = Path(__file__).resolve().parent.parent / "assets"
RATE = 22050


def write(name, seconds, value):
    """`value(t)` is the sound at t seconds, about -1 to 1."""
    samples = array.array("h", (int(max(-1.0, min(1.0, value(i / RATE))) * 32000) for i in range(int(seconds * RATE))))
    if sys.byteorder == "big":
        samples.byteswap()
    with wave.open(str(ASSETS / name), "wb") as out:
        out.setnchannels(1)
        out.setsampwidth(2)
        out.setframerate(RATE)
        out.writeframes(samples.tobytes())


def noise(seed, dullness):
    """Noise with its high part taken out: `dullness(t)` from 0, all of it, to 1, none."""
    source, last = random.Random(seed), 0.0

    def at(t):
        nonlocal last
        last += (source.uniform(-1.0, 1.0) - last) * (1.0 - dullness(t))
        return last

    return at


def launch(name, seed, shots, gap, loud):
    hiss = [noise(seed + i, lambda t: 0.55 + 0.35 * min(t, 1.0)) for i in range(shots)]

    def value(t):
        total = 0.0
        for i, h in enumerate(hiss):
            since = t - i * gap
            if since >= 0.0:
                total += h(since) * min(since / 0.02, 1.0) * math.exp(-since * 4.0)
        return total * loud

    write(name, 1.2, value)


def burst(name, seed, seconds, fade, loud):
    rumble = noise(seed, lambda t: min(0.75 + 0.2 * t / seconds, 0.97))
    write(name, seconds, lambda t: rumble(t) * math.exp(-t * fade) * loud
          + 0.5 * math.sin(2 * math.pi * 70 * math.exp(-t * 3) * t) * math.exp(-t * fade * 1.5))


launch("launch1.wav", 1, 4, 0.06, 0.8)
launch("launch2.wav", 11, 6, 0.08, 0.9)
burst("blast.wav", 21, 0.9, 6.0, 1.6)
# A tone that climbs until the strike, 1.6 seconds in.
write("charge.wav", 1.6, lambda t: 0.35 * math.sin(2 * math.pi * (120 * t + 170 * t * t)) * min(t, 1.0))
burst("strike.wav", 31, 1.8, 2.5, 2.2)
write("empty.wav", 0.08, lambda t: 0.5 * math.sin(2 * math.pi * 1900 * t) * math.exp(-t * 90.0))


def hum(name):
    """The open hole, over and over: every tone has whole turns in it, and the noise goes over into itself."""
    seconds, blend = 3.0, 0.5
    hiss = noise(51, lambda t: 0.93)
    count, extra = int(RATE * seconds), int(RATE * blend)
    air = [hiss(i / RATE) for i in range(count + extra)]
    for i in range(extra):
        k = i / extra
        air[i] = air[i] * math.sqrt(k) + air[count + i] * math.sqrt(1.0 - k)
    turn = 2 * math.pi

    def value(t):
        slow = 0.75 + 0.25 * math.sin(turn * t * 4 / 3)
        tones = 0.22 * math.sin(turn * 56 * t) + 0.14 * math.sin(turn * 84 * t + math.sin(turn * t * 2 / 3))
        return tones * slow + air[min(int(t * RATE + 0.5), count - 1)] * 0.9

    write(name, seconds, value)


def sweep(name, seed, seconds, low, high, loud):
    """A tone from `low` to `high` turns a second in a breath of noise, fading at both ends."""
    air = noise(seed, lambda t: 0.85)

    def value(t):
        part = t / seconds
        fade = min(part / 0.08, 1.0) * (1.0 - part) ** 1.5
        return (0.5 * math.sin(2 * math.pi * (low * t + (high - low) * t * part / 2)) + air(t)) * fade * loud

    write(name, seconds, value)


# The Rift Inducer.
sweep("rift_shot.wav", 41, 0.6, 520, 90, 0.8)
sweep("rift_swallow.wav", 42, 0.8, 70, 380, 0.7)
sweep("rift_close.wav", 43, 0.5, 260, 40, 0.8)
hum("rift_open.wav")
launch("annihilator_shot.wav", 51, 1, 0.0, 0.9)
launch("decimator_shot.wav", 52, 2, 0.05, 0.9)
sweep("mine_bounce.wav", 53, 0.15, 900, 500, 0.4)


def thump(name, seed, seconds):
    """A deep note that falls away under a puff of air: a charge leaving its tube."""
    air = noise(seed, lambda t: min(0.7 + 0.8 * t, 0.96))
    write(name, seconds, lambda t: 0.7 * math.sin(2 * math.pi * (60 * t + 9 * (1.0 - math.exp(-t * 14.0)))) * math.exp(-t * 9.0)
          + air(t) * math.exp(-t * 7.0) * 0.8)


thump("nitro_shot.wav", 61, 0.7)


def crackle(name, seed, seconds, every, fade, loud):
    """Sparks: short bursts of noise at uneven times, over a low buzz of 100 turns a second."""
    source, hiss = random.Random(seed), noise(seed, lambda t: 0.3)
    times, at = [], 0.0
    while at < seconds:
        times.append((at, source.uniform(0.4, 1.0)))
        at += source.uniform(0.3, 1.7) * every

    def value(t):
        sparks = sum(size * math.exp(-(t - start) * 160.0) for start, size in times if 0.0 <= t - start < 0.05)
        buzz = 0.18 * math.copysign(1.0, math.sin(2 * math.pi * 100 * t))
        return (hiss(t) * sparks + buzz) * math.exp(-t * fade) * loud

    write(name, seconds, value)


# The Spitting Hydra.
crackle("hydra_shot.wav", 71, 0.9, 0.012, 3.5, 1.0)
crackle("hydra_charge.wav", 72, 1.0, 0.03, 0.0, 0.5)
sweep("hydra_take.wav", 73, 0.12, 700, 1100, 0.6)
sweep("hydra_fizzle.wav", 74, 0.3, 300, 80, 0.5)


def rack(name, seed, seconds):
    """Two clacks, as of a pump pulled back and pushed home."""
    hiss = noise(seed, lambda t: 0.5)

    def value(t):
        clacks = sum(math.exp(-(t - at) * 60.0) * (1.0 if at < 0.1 else 0.8) for at in (0.0, 0.16) if t >= at)
        return (hiss(t) + 0.3 * math.sin(2 * math.pi * 420 * t)) * clacks * 0.7

    write(name, seconds, value)


# The Shock Blaster.
thump("blaster_shot.wav", 81, 0.8)
rack("blaster_pump.wav", 82, 0.35)
crackle("blaster_charge.wav", 83, 1.0, 0.05, 0.0, 0.45)
crackle("blaster_beam.wav", 84, 1.2, 0.006, 2.0, 1.0)


def crack(name, seed, seconds, deep, fade):
    """One hard shot: a burst of noise over a short note of `deep` turns a second that falls."""
    hiss = noise(seed, lambda t: min(0.25 + 3.0 * t, 0.92))
    write(name, seconds, lambda t: 0.9 * hiss(t) * math.exp(-t * fade) * 1.6
          + 0.6 * math.sin(2 * math.pi * (deep * t + 4 * (1.0 - math.exp(-t * 30.0)))) * math.exp(-t * fade * 0.8))


# The N60 Storm.
crack("storm_shot.wav", 91, 0.3, 110, 22.0)
crack("hurricane_shot.wav", 92, 0.35, 75, 16.0)


def squelch(name, seed, seconds, high, low, wet, loud):
    """Something wet: a bubbling note from `high` down to `low` turns a second under soft noise."""
    hiss = noise(seed, lambda t: 0.8)

    def value(t):
        part = t / seconds
        fade = min(part / 0.04, 1.0) * (1.0 - part) ** 2
        note = math.sin(2 * math.pi * (high * t + (low - high) * t * part / 2) + 2.5 * math.sin(2 * math.pi * wet * t))
        return (0.55 * note + 0.8 * hiss(t) * (0.6 + 0.4 * math.sin(2 * math.pi * wet * 1.5 * t))) * fade * loud

    write(name, seconds, value)


# The Infector.
squelch("infector_shot.wav", 101, 0.45, 420, 120, 17, 0.9)
squelch("infecto_bomb_shot.wav", 102, 0.6, 260, 70, 13, 1.0)
squelch("infector_bounce.wav", 103, 0.18, 300, 180, 24, 0.5)
squelch("infector_burst.wav", 104, 0.5, 200, 60, 21, 0.8)
squelch("infecto_bomb_burst.wav", 105, 0.9, 150, 40, 15, 1.0)


def swish(name, seed, seconds, loud):
    """Something long and thin through the air, with a crack at its end."""
    air, snap = noise(seed, lambda t: 0.9 - 0.45 * math.sin(math.pi * min(t / seconds, 1.0))), noise(seed + 1, lambda t: 0.15)

    def value(t):
        part, since = t / seconds, t - 0.55 * seconds
        crack = snap(t) * math.exp(-since * 60.0) if since > 0.0 else 0.0
        return (1.8 * air(t) * math.sin(math.pi * part) ** 2 + 0.7 * crack) * loud

    write(name, seconds, value)


def plasma(name):
    """A low buzz, over and over: every tone has whole turns in its two seconds."""
    turn = 2 * math.pi
    write(name, 2.0, lambda t: (0.3 * math.sin(turn * 60 * t + 0.8 * math.sin(turn * 120 * t)) + 0.16 * math.sin(turn * 181 * t))
          * (0.75 + 0.15 * math.sin(turn * 3 * t) + 0.1 * math.sin(turn * 7.5 * t)))


# The Plasma Whip.
plasma("whip_hum.wav")
swish("whip_swing.wav", 111, 0.45, 0.9)
crackle("whip_hit.wav", 113, 0.35, 0.02, 9.0, 1.0)


def suction(name, seed, seconds):
    """Air drawn in, over and over: its last half second goes over into what comes before its start."""
    hiss, count, over = noise(seed, lambda t: 0.82), int(seconds * RATE), RATE // 2
    raw = [hiss(0.0) for _ in range(count + over)]
    turn = 2 * math.pi

    def value(t):
        i = round(t * RATE)
        into = max(0.0, (i - (count - over)) / over)
        air = raw[i + over] * math.sqrt(1.0 - into) + (raw[i - (count - over)] if into > 0.0 else 0.0) * math.sqrt(into)
        return 1.9 * air * (0.8 + 0.2 * math.sin(turn * 4 * t)) + 0.14 * math.sin(turn * 92 * t + 1.2 * math.sin(turn * 4 * t))

    write(name, seconds, value)


# The Suck Cannon.
suction("suck_loop.wav", 121, 2.0)
squelch("suck_swallow.wav", 122, 0.35, 90, 480, 11, 0.9)
crack("suck_shot.wav", 123, 0.4, 60, 12.0)
crack("vortex_shot.wav", 124, 0.6, 45, 8.0)
crackle("suck_crate.wav", 125, 0.5, 0.03, 7.0, 1.0)

# The Agents of Doom.
squelch("agents_spawn.wav", 131, 0.5, 180, 700, 17, 0.8)
crack("agents_step.wav", 132, 0.08, 210, 60.0)
crack("agents_bullet.wav", 133, 0.3, 120, 18.0)
launch("agents_rocket.wav", 134, 1, 0.1, 0.9)
burst("agents_burst.wav", 135, 1.0, 5.0, 1.8)
suction("agents_jets.wav", 136, 2.0)


def motor(name, turns):
    """A small motor, over and over: every tone has whole turns in its second."""
    turn = 2 * math.pi
    write(name, 1.0, lambda t: 0.22 * math.sin(turn * turns * t + 0.6 * math.sin(turn * 24 * t)) + 0.1 * math.sin(turn * 2 * turns * t))


# The Flux Rifle.
crack("flux_shot.wav", 141, 0.8, 90, 6.0)
motor("flux_zoom_in.wav", 340)
motor("flux_zoom_out.wav", 260)

# The Holo Shield Glove.
swish("holo_throw.wav", 151, 0.4, 0.8)
crack("holo_refused.wav", 152, 0.15, 170, 30.0)
squelch("holo_unfold.wav", 153, 0.6, 140, 620, 23, 0.7)
crackle("holo_hit.wav", 154, 0.4, 0.02, 8.0, 1.0)
plasma("holo_hum.wav")


def warble(name):
    """The Qwack-O-Ray's ray: two notes that wobble against each other, over and over with whole turns in its two seconds."""
    turn = 2 * math.pi
    write(name, 2.0, lambda t: (0.24 * math.sin(turn * 220 * t + 9.0 * math.sin(turn * 5 * t)) + 0.16 * math.sin(turn * 331 * t + 6.0 * math.sin(turn * 7.5 * t))
                                + 0.08 * math.sin(turn * 110 * t)) * (0.85 + 0.15 * math.sin(turn * 10 * t)))


def quack(name, seed, calls, high, loud):
    """`calls` quacks one after the other: a reedy buzz that falls, each a little lower."""
    hiss = noise(seed, lambda t: 0.5)
    each, gap = 0.16, 0.05

    def value(t):
        call = int(t / (each + gap))
        part = (t - call * (each + gap)) / each
        if call >= calls or part >= 1.0:
            return 0.0
        pitch = (high - 25 * call) * (1.1 - 0.35 * part)
        reed = sum(math.sin(2 * math.pi * pitch * n * t) / n * (1.6 if n in (4, 5, 6) else 1.0) for n in range(1, 11))
        return (0.33 * reed + 0.25 * hiss(t)) * math.sin(math.pi * min(part * 3.0, 0.5 + part / 2)) * loud

    write(name, calls * (each + gap), value)


# The Qwack-O-Ray.
warble("qwack_ray.wav")
squelch("qwack_turn.wav", 161, 0.6, 180, 900, 19, 0.9)
quack("qwack_quack.wav", 162, 2, 265, 0.9)
quack("qwack_ends.wav", 163, 1, 330, 1.0)
squelch("qwack_bounce.wav", 164, 0.14, 520, 380, 20, 0.5)
crack("qwack_burst.wav", 165, 0.45, 95, 12.0)
crack("qwack_peck.wav", 166, 0.7, 60, 8.0)
