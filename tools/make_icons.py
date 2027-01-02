#!/usr/bin/env python3
"""Draws our own icons and Weapons screen pictures into assets/, for players without RAC3: three missiles for
the RY3NO, a black hole for the Rift Inducer, a missile and a mine for the Annihilator,
a charge that goes off for the Nitro Launcher, three bolts for the Spitting Hydra, a shotgun's blast for the Shock Blaster, bullets off a wall
for the N60 Storm, a scope for the Flux Rifle and a duck for the Qwack-O-Ray."""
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


def hole(x, y, paint):
    """A dark middle with a bright rim, and arms that wind into it."""
    distance, angle = math.hypot(x, y), math.atan2(y, x)
    if distance < 0.36:
        return paint["middle"]
    if distance < 0.46:
        return paint["rim"]
    if distance < 0.94:
        # Three arms, thinner further out.
        turn = (angle * 3 / (2 * math.pi) + 1.1 * math.log(distance / 0.46) * 3 / 2) % 1
        width = 0.62 * (0.94 - distance) / 0.48 + 0.12
        if turn < width:
            return paint["arm"] if turn < width * 0.6 else paint["shade"]
    return None


def rocket(x, y, paint):
    """One missile above, and a mine it has thrown."""
    dx, dy = x - 0.5, y - 0.55
    distance = math.hypot(dx, dy)
    if distance < 0.27:
        return paint["mine"] if distance < 0.23 else paint["edge"]
    spikes = abs(math.remainder(math.atan2(dy, dx), math.pi / 3))
    if distance < 0.42 and spikes * distance < (0.42 - distance) * 0.6:
        return paint["nose"]
    c = s = math.sqrt(0.5)
    dx, dy = (x + 0.12) / 1.75, (y + 0.12) / 1.75
    along, across = dx * c - dy * s, dy * c + dx * s
    here = part(along, across)
    if here:
        return paint[here]
    return paint["edge"] if any(part(along + a, across + b) for a, b in ((0.02, 0), (-0.02, 0), (0, 0.02), (0, -0.02))) else None


def charge(x, y, paint):
    """A ball with a band around it, on its way up from a trail, in the points of a burst."""
    distance = math.hypot(x, y)
    if distance < 0.44:
        if abs(y + x * 0.35) < 0.1:
            return paint["nose"]
        return paint["body"] if x + y < 0.12 else paint["shade"]
    if distance < 0.5:
        return paint["edge"]
    point = abs(math.remainder(math.atan2(y, x), math.pi / 5)) / (math.pi / 10)
    if distance < 0.94 - 0.36 * point:
        return paint["flame"] if distance < 0.78 - 0.24 * point else paint["fin"]
    return None


def bolts(x, y, paint):
    """Three bolts of lightning that leave one place."""
    if math.hypot(x, y - 0.8) < 0.14:
        return paint["body"]
    found = None
    for lean in (-0.95, 0.0, 0.95):
        way = math.hypot(lean, 1.65)
        ahead, side = (lean / way, -1.65 / way), (1.65 / way, lean / way)
        corners = [(ahead[0] * d + side[0] * o, 0.8 + ahead[1] * d + side[1] * o)
                   for d, o in ((0.0, 0.0), (0.6, 0.13), (0.5, -0.1), (1.12, 0.1), (1.02, -0.1), (1.62, 0.0))]
        for i, ((ax, ay), (bx, by)) in enumerate(zip(corners, corners[1:])):
            dx, dy = bx - ax, by - ay
            t = max(0.0, min(1.0, ((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy)))
            off, wide = math.hypot(x - ax - t * dx, y - ay - t * dy), 0.06 - 0.01 * (i + t)
            if off < wide:
                return paint["body"]
            if off < wide + 0.045:
                found = paint["bolt"]
    return found


def blast(x, y, paint):
    """A wide barrel from below and its shot, a fan of seven pellets with their trails."""
    if abs(x) < 0.3 and 0.35 < y < 0.95:
        return paint["body"] if abs(x) < 0.22 and y > 0.45 else paint["bolt"]
    for i in range(7):
        a = math.radians(-54 + 18 * i)
        along, off = (x * math.sin(a) - (y - 0.4) * math.cos(a)), (x * math.cos(a) + (y - 0.4) * math.sin(a))
        far = 1.25 if i % 2 == 0 else 1.0
        if math.hypot(along - far, off) < 0.09:
            return paint["body"]
        if 0.25 < along < far and abs(off) < 0.06 * (along - 0.15) / far:
            return paint["bolt"]
    return None


def bounce(x, y, paint):
    """Three bullets in a row, the first of which has come off the wall on the right."""
    if 0.8 < x < 0.95 and abs(y) < 0.9:
        return paint["shade"]
    for (bx, by), (ax, ay) in (((-0.1, 0.5), (1, -1)), ((0.45, -0.05), (1, -1)), ((0.3, -0.62), (-1, -1))):
        c, s = ax * math.sqrt(0.5), ay * math.sqrt(0.5)
        along, off = (x - bx) * c + (y - by) * s, abs((y - by) * c - (x - bx) * s)
        if math.hypot(max(along, 0.0) * 0.6, off) < 0.1 and along > -0.05:
            return paint["body"]
        if -0.6 < along <= -0.05 and off < 0.1 * (along + 0.6) / 0.55:
            return paint["flame"] if along > -0.3 else paint["fin"]
    return None


def infected(x, y, paint):
    """A big drop with three small ones flying off it."""
    for bx, by, size in ((0.62, -0.55, 0.2), (-0.68, -0.42, 0.15), (0.3, -0.82, 0.1)):
        if math.hypot(x - bx, y - by) < size:
            return paint["bolt"]
    wobble = 0.56 + 0.05 * math.sin(3 * math.atan2(y - 0.25, x + 0.05))
    r = math.hypot(x + 0.05, y - 0.25)
    if math.hypot(x + 0.25, y - 0.02) < 0.13:
        return paint["shine"]
    return paint["body"] if r < wobble * 0.82 else paint["shade"] if r < wobble else None


def lash(x, y, paint):
    """A handle below, and the whip that winds out of it."""
    c, s = math.cos(math.radians(50)), math.sin(math.radians(50))
    along, across = (x + 0.45) * c - (y - 0.55) * s, (x + 0.45) * s + (y - 0.55) * c
    if -0.32 < along < 0.24 and abs(across) < (0.13 if along > 0.1 else 0.09):
        return paint["body"] if along > 0.1 else paint["shade"]
    best = 9.0
    for i in range(61):
        t = i / 60
        px, py = -0.28 + 1.05 * t + 0.1 * math.sin(7 * t), 0.35 - 0.95 * t + 0.33 * math.sin(6.5 * t)
        best = min(best, math.hypot(x - px, y - py) / (1.25 - 0.75 * t))
    return paint["shine"] if best < 0.035 else paint["bolt"] if best < 0.085 else None


def suck(x, y, paint):
    """A crate on its way into the mouth of a gun, between the rings of the vortex."""
    if x < -0.62:
        half = 0.34 + 0.12 * (-0.62 - x)
        return None if abs(y) > half or x < -1.2 else paint["shade"] if y > half * 0.3 else paint["body"]
    for i, at in enumerate((-0.4, -0.02, 0.4, 0.86)):
        tall = 0.3 + 0.17 * i
        if abs(math.hypot((x - at) / (0.3 * tall), y / tall) - 1.0) < 0.1:
            return paint["bolt"]
    # Turned a little.
    c, s = math.cos(0.35), math.sin(0.35)
    u, v = (x - 0.2) * c + (y - 0.02) * s, (y - 0.02) * c - (x - 0.2) * s
    if max(abs(u), abs(v)) < 0.25:
        return paint["edge"] if max(abs(u), abs(v)) > 0.19 or abs(u - v) < 0.04 else paint["crate"]
    return None


def draw(name, width, height, paint, colour=colour):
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


def robot(x, y, paint):
    """Two of its little robots, one before the other."""
    for px, py, size in ((-0.34, 0.12, 0.8), (0.3, 0.0, 1.05)):
        u, v = (x - px) / size, (y - py) / size
        edge = None
        for grow in (0.0, 0.035):
            def inside(x0, y0, x1, y1):
                return x0 - grow <= u <= x1 + grow and y0 - grow <= v <= y1 + grow
            if grow == 0.0:
                if inside(-0.27, -0.42, 0.27, -0.24) or math.hypot(u, v + 0.66) < 0.055:
                    return paint["bolt"]
            if inside(-0.34, -0.52, 0.34, -0.12):
                edge = edge or ("body" if grow == 0.0 else "edge")
            elif inside(-0.4, -0.06, 0.4, 0.36):
                edge = edge or ("body" if v < 0.16 else "shade") if grow == 0.0 else edge or "edge"
            elif inside(-0.3, 0.36, -0.16, 0.58) or inside(0.16, 0.36, 0.3, 0.58) or inside(-0.03, -0.66, 0.03, -0.5):
                edge = edge or ("shade" if grow == 0.0 else "edge")
            elif inside(-0.42, 0.58, -0.1, 0.72) or inside(0.1, 0.58, 0.42, 0.72):
                edge = edge or ("shade" if grow == 0.0 else "edge")
        if edge:
            return paint[edge]
    return None


def sight(x, y, paint):
    """A scope's round window with its lines, and a beam through the middle of it."""
    distance = math.hypot(x, y)
    if abs(y - x * 0.35) < 0.05 and distance < 1.15:
        return paint["shine"]
    if abs(y - x * 0.35) < 0.11 and distance < 1.1:
        return paint["bolt"]
    if 0.66 < distance < 0.84:
        return paint["body"] if distance < 0.78 else paint["shade"]
    if distance < 0.95 and distance > 0.25 and min(abs(x), abs(y)) < 0.045:
        return paint["body"]
    return None


def shield(x, y, paint):
    """An oval shield seen from a little aside, with arms that wind about its middle."""
    across, up = (x + 0.25 * y) / 0.78, (y - 0.1 * x) / 0.86
    distance = math.hypot(across, up)
    if 0.8 < distance < 1.0:
        return paint["body"] if distance < 0.94 else paint["edge"]
    if distance < 0.16:
        return paint["shine"]
    if distance < 0.66 and math.cos(5 * math.atan2(up, across) + 5.5 * distance) > 0.25:
        return paint["bolt"]
    if distance < 0.8:
        return paint["shade"]
    return None


def duck(x, y, paint):
    """A duck that looks to the right, with a spiral of the ray behind its back."""
    def oval(cx, cy, wide, high, grow=0.0):
        return ((x - cx) / (wide + grow)) ** 2 + ((y - cy) / (high + grow)) ** 2 < 1.0

    if math.hypot(x - 0.42, y + 0.42) < 0.06:
        return paint["edge"]
    for name, shape in (("bolt", (0.72, -0.28, 0.24, 0.09)), ("shade", (-0.14, 0.22, 0.34, 0.17)), ("body", (0.32, -0.36, 0.29, 0.29)), ("body", (-0.08, 0.28, 0.6, 0.38))):
        if oval(*shape):
            return paint[name]
    if -0.92 < x < -0.5 and abs(y - 0.02 - (x + 0.5) * 0.55) < 0.17 * (x + 0.95) / 0.45:
        return paint["body"]
    if any(oval(*shape, 0.05) for shape in ((0.72, -0.28, 0.24, 0.09), (0.32, -0.36, 0.29, 0.29), (-0.08, 0.28, 0.6, 0.38))):
        return paint["edge"]
    if 0.62 < y < 0.84 and (abs(x + 0.2) < 0.05 or abs(x - 0.1) < 0.05) or 0.78 < y < 0.88 and (-0.25 < x < 0.0 or 0.05 < x < 0.3):
        return paint["bolt"]
    distance = math.hypot(x, y)
    if 0.5 < distance < 0.98 and math.cos(3 * math.atan2(y, x) + 9.0 * distance) > 0.72:
        return paint["shine"]
    return None


draw("ry3no_icon.png", 256, 256, GREY)
draw("ry3no_picture.png", 384, 256, PAINT)
draw("rift_inducer_icon.png", 256, 256, {"middle": (30,) * 3, "rim": (255,) * 3, "arm": (225,) * 3, "shade": (150,) * 3}, hole)
draw("rift_inducer_picture.png", 384, 256,
     {"middle": (18, 8, 30), "rim": (236, 214, 255), "arm": (164, 84, 240), "shade": (92, 38, 160)}, hole)
draw("annihilator_icon.png", 256, 256, GREY | {"mine": (190,) * 3}, rocket)
draw("annihilator_picture.png", 384, 256, PAINT | {"mine": (70, 76, 92)}, rocket)
draw("nitro_launcher_icon.png", 256, 256, GREY, charge)
draw("nitro_launcher_picture.png", 384, 256, PAINT, charge)
draw("spitting_hydra_icon.png", 256, 256, GREY | {"bolt": (140,) * 3}, bolts)
draw("spitting_hydra_picture.png", 384, 256, PAINT | {"bolt": (60, 110, 240)}, bolts)
draw("shock_blaster_icon.png", 256, 256, GREY | {"bolt": (140,) * 3}, blast)
draw("shock_blaster_picture.png", 384, 256, PAINT | {"bolt": (240, 130, 30)}, blast)
draw("n60_storm_icon.png", 256, 256, GREY, bounce)
draw("n60_storm_picture.png", 384, 256, PAINT, bounce)
draw("infector_icon.png", 256, 256, {"body": (200,) * 3, "shade": (120,) * 3, "bolt": (230,) * 3, "shine": (255,) * 3}, infected)
draw("infector_picture.png", 384, 256, {"body": (130, 190, 20), "shade": (62, 110, 12), "bolt": (160, 215, 40), "shine": (235, 255, 170)}, infected)
draw("plasma_whip_icon.png", 256, 256, {"body": (200,) * 3, "shade": (130,) * 3, "bolt": (170,) * 3, "shine": (255,) * 3}, lash)
draw("plasma_whip_picture.png", 384, 256, {"body": (150, 90, 220), "shade": (80, 80, 95), "bolt": (255, 70, 40), "shine": (255, 225, 200)}, lash)
draw("suck_cannon_icon.png", 256, 256, {"body": (220,) * 3, "shade": (140,) * 3, "bolt": (170,) * 3, "crate": (245,) * 3, "edge": (110,) * 3}, suck)
draw("suck_cannon_picture.png", 384, 256, {"body": (196, 200, 210), "shade": (110, 116, 130), "bolt": (70, 130, 235), "crate": (206, 150, 84), "edge": (116, 74, 34)}, suck)
draw("agents_icon.png", 256, 256, {"body": (225,) * 3, "shade": (150,) * 3, "bolt": (255,) * 3, "edge": (60,) * 3}, robot)
draw("agents_picture.png", 384, 256, {"body": (176, 186, 204), "shade": (92, 98, 116), "bolt": (90, 200, 255), "edge": (28, 30, 40)}, robot)
draw("flux_rifle_icon.png", 256, 256, {"body": (225,) * 3, "shade": (150,) * 3, "bolt": (170,) * 3, "shine": (255,) * 3}, sight)
draw("flux_rifle_picture.png", 384, 256, {"body": (186, 194, 208), "shade": (96, 104, 122), "bolt": (60, 200, 70), "shine": (225, 255, 215)}, sight)
draw("holo_shield_icon.png", 256, 256, {"body": (225,) * 3, "edge": (150,) * 3, "bolt": (235,) * 3, "shine": (255,) * 3, "shade": (70,) * 3}, shield)
draw("holo_shield_picture.png", 384, 256, {"body": (70, 130, 255), "edge": (30, 60, 160), "bolt": (120, 180, 255), "shine": (235, 245, 255), "shade": (20, 30, 74)}, shield)
draw("qwack_icon.png", 256, 256, {"body": (235,) * 3, "shade": (190,) * 3, "bolt": (150,) * 3, "edge": (30,) * 3, "shine": (120,) * 3}, duck)
draw("qwack_picture.png", 384, 256, {"body": (255, 214, 50), "shade": (226, 170, 26), "bolt": (250, 130, 26), "edge": (40, 26, 20), "shine": (70, 110, 255)}, duck)
