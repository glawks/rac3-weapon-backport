#!/usr/bin/env python3
"""Draws our own RY3NO icon and Weapons screen picture into assets/, for players without RAC3: three missiles."""
import math
import struct
import zlib
from pathlib import Path

ASSETS = Path(__file__).resolve().parent.parent / "assets"
FINE = 4  # points across a pixel

# Each missile: where it is, its angle in degrees and its length. The picture is 2 high, y down.
MISSILES = [(-0.42, 0.18, -68, 0.95), (0.42, 0.18, -22, 0.95), (0.05, -0.12, -45, 1.25)]
PAINT = {"body": (226, 228, 232), "shade": (150, 156, 168), "nose": (240, 110, 30), "fin": (205, 85, 25),
         "flame": (255, 205, 90), "edge": (24, 26, 34)}
GREY = {"body": (235,) * 3, "shade": (175,) * 3, "nose": (255,) * 3, "fin": (150,) * 3, "flame": (205,) * 3,
        "edge": (30,) * 3}


def part(along, across):
    """Which part of a missile of length 1 is there, its middle at 0 and its nose at 0.5. None outside."""
    side = abs(across)
    if 0.2 <= along <= 0.5 and side <= 0.13 * math.sqrt(max(0.0, 1 - ((along - 0.2) / 0.3) ** 2)):
        return "nose"
    if -0.3 <= along < 0.2 and side <= 0.13:
        return "body" if across < 0.04 else "shade"
    if -0.36 <= along < -0.08 and side <= 0.13 + (-0.08 - along) * 0.55:
        return "fin"
    if -0.62 <= along < -0.3 and side <= 0.09 * (along + 0.62) / 0.32:
        return "flame"
    return None


def colour(x, y, paint):
    found = None
    for px, py, angle, length in MISSILES:
        c, s = math.cos(math.radians(angle)), math.sin(math.radians(angle))
        dx, dy = (x - px) / length, (y - py) / length
        along, across = dx * c + dy * s, dy * c - dx * s
        here = part(along, across)
        if here:
            found = paint[here]
        elif any(part(along + a, across + b) for a, b in ((0.03, 0), (-0.03, 0), (0, 0.03), (0, -0.03))):
            found = paint["edge"]
    return found


def draw(name, width, height, paint):
    rows = b""
    for j in range(height):
        row = bytearray([0])
        for i in range(width):
            hits = [colour(((i + (a + 0.5) / FINE) * 2 - width) / height, (j + (b + 0.5) / FINE) * 2 / height - 1, paint)
                    for a in range(FINE) for b in range(FINE)]
            hits = [h for h in hits if h]
            row += bytes(sum(h[k] for h in hits) // len(hits) for k in range(3)) if hits else bytes(3)
            row.append(255 * len(hits) // FINE ** 2)
        rows += bytes(row)

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    (ASSETS / name).write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">2I5B", width, height, 8, 6, 0, 0, 0))
                                + chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))


draw("ry3no_icon.png", 32, 32, GREY)
draw("ry3no_picture.png", 384, 256, PAINT)
