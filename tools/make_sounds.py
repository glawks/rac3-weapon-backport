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
