#!/usr/bin/env python3
"""Writes the Disc Blade Gun's own mesh, pictures and sounds into assets/, for players without RAC3. It uses the
writers of the other three scripts here, which write their own files again on the way."""
import math

from make_icons import draw
from make_meshes import write as write_mesh
from make_sounds import noise, write as write_sound

TEETH = 8


def edge(degrees):
    """How far the blade reaches there, 0.72 to 1: teeth that lean one way."""
    part = degrees * TEETH / 360 % 1
    return 0.72 + 0.28 * (part / 0.8 if part < 0.8 else (1 - part) / 0.2)


def disc():
    """Flat across +Z, 1 in radius, a little thicker in the middle."""
    parts = []
    for colour, reach, height in (([0.62, 0.66, 0.72, 1.0], edge, 0.04), ([1.0, 0.5, 0.12, 1.0], lambda _: 0.34, 0.09)):
        points, faces = [(0.0, 0.0, height), (0.0, 0.0, -height)], []
        steps = range(0, 360, 9)
        for a in steps:
            points.append((reach(a) * math.cos(math.radians(a)), reach(a) * math.sin(math.radians(a)), 0.0))
        for i in range(len(steps)):
            j = (i + 1) % len(steps)
            faces += [(0, 2 + i, 2 + j), (1, 2 + j, 2 + i)]
        parts.append({"points": points, "faces": faces, "colour": colour})
    write_mesh("disc_blade.glb", parts)


def blade(x, y, paint):
    distance, angle = math.hypot(x, y), math.degrees(math.atan2(y, x))
    if distance < 0.13:
        return None
    if distance < 0.3:
        return paint["hub"]
    if distance < 0.36:
        return paint["edge"]
    reach = 0.92 * edge(angle)
    if distance < reach - 0.07:
        return paint["blade"]
    return paint["rim"] if distance < reach else None


def ring(name, seconds, tones, fade, loud, seed):
    """Struck metal: `tones` that die away, the higher the sooner, and a breath of noise at the start."""
    air = noise(seed, lambda t: 0.3)

    def value(t):
        ringing = sum(math.sin(2 * math.pi * f * t) * math.exp(-t * fade * (1 + i)) for i, f in enumerate(tones)) / len(tones)
        return (ringing + air(t) * math.exp(-t * 60.0)) * loud * min(t / 0.002, 1.0)

    write_sound(name, seconds, value)


def hum():
    """A whirr, over and over: every tone has whole turns in it."""
    turn = 2 * math.pi

    def value(t):
        flutter = 0.6 + 0.4 * math.sin(turn * 22 * t)
        return (0.3 * math.sin(turn * 220 * t) + 0.18 * math.sin(turn * 442 * t) + 0.1 * math.sin(turn * 880 * t)) * flutter

    write_sound("disc_hum.wav", 1.0, value)


def shot():
    air = noise(61, lambda t: 0.6)
    write_sound("disc_shot.wav", 0.35, lambda t: (0.45 * math.sin(2 * math.pi * (900 * t - 900 * t * t)) + air(t) * 0.8)
                * math.exp(-t * 12.0) * min(t / 0.004, 1.0))


GREY = {"hub": (200,) * 3, "edge": (30,) * 3, "blade": (235,) * 3, "rim": (150,) * 3}
PAINT = {"hub": (240, 130, 40), "edge": (24, 26, 34), "blade": (206, 212, 222), "rim": (120, 128, 144)}
disc()
draw("disc_blade_icon.png", 256, 256, GREY, blade)
draw("disc_blade_picture.png", 384, 256, PAINT, blade)
ring("disc_bounce.wav", 0.5, (2300, 3750, 5400), 9.0, 0.9, 62)
ring("disc_hit.wav", 0.25, (700, 1500), 22.0, 1.0, 63)
hum()
shot()
