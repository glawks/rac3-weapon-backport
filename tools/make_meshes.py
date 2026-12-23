#!/usr/bin/env python3
"""Writes our own meshes and pictures into assets/: the missile, the marks, the ball, the glows, the ribbon and the ray.

The glows, the ribbon and the ray name a picture beside them. When the player has RAC3, the mod copies
those meshes into another folder beside RAC3's own pictures (src/shared/rac3_data.cpp).
"""
import json
import math
import struct
import zlib
from pathlib import Path

ASSETS = Path(__file__).resolve().parent.parent / "assets"
FLOAT, SHORT, BYTE = 5126, 5123, 5121


def write(name, parts, picture=None, joints=0):
    """`parts` are dicts of points, faces and colour (RGBA), and if wanted uvs, colours and joint (one each a point)."""
    doc = {
        "asset": {"version": "2.0", "generator": "rac3-weapon-backport"},
        "scene": 0, "scenes": [{"nodes": [0]}], "nodes": [{"mesh": 0}],
        "meshes": [{"primitives": []}], "materials": [], "accessors": [], "bufferViews": [],
    }
    body = b""

    def accessor(kind, component, rows, **more):
        nonlocal body
        letter = {FLOAT: "f", SHORT: "H", BYTE: "B"}[component]
        data = b"".join(struct.pack(f"<{len(r)}{letter}", *r) for r in rows)
        doc["bufferViews"].append({"buffer": 0, "byteOffset": len(body), "byteLength": len(data)})
        body += data + b"\0" * (-len(data) % 4)
        doc["accessors"].append({"bufferView": len(doc["bufferViews"]) - 1, "componentType": component,
                                 "count": len(rows), "type": kind, **more})
        return len(doc["accessors"]) - 1

    if picture:
        # Clamped at its edges.
        doc |= {"images": [{"uri": picture}], "samplers": [{"wrapS": 33071, "wrapT": 33071}],
                "textures": [{"source": 0, "sampler": 0}]}
    for part in parts:
        points = part["points"]
        attributes = {"POSITION": accessor("VEC3", FLOAT, points, min=[min(p[i] for p in points) for i in range(3)],
                                           max=[max(p[i] for p in points) for i in range(3)])}
        if "uvs" in part:
            attributes["TEXCOORD_0"] = accessor("VEC2", FLOAT, part["uvs"])
        if "colours" in part:
            attributes["COLOR_0"] = accessor("VEC4", FLOAT, part["colours"])
        if joints:
            attributes["JOINTS_0"] = accessor("VEC4", BYTE, [(j, 0, 0, 0) for j in part["joint"]])
            attributes["WEIGHTS_0"] = accessor("VEC4", FLOAT, [(1.0, 0.0, 0.0, 0.0)] * len(points))
        surface = {"baseColorFactor": part["colour"], "metallicFactor": 0, "roughnessFactor": 1}
        if picture:
            surface["baseColorTexture"] = {"index": 0}
        doc["materials"].append({"doubleSided": True, "pbrMetallicRoughness": surface})
        doc["meshes"][0]["primitives"].append({
            "attributes": attributes, "material": len(doc["materials"]) - 1,
            "indices": accessor("SCALAR", SHORT, [(i,) for f in part["faces"] for i in f])})
    if joints:
        # All at the origin: the mod gives every joint its place.
        doc["nodes"][0]["skin"] = 0
        doc["nodes"] += [{"name": f"joint_{j:03}"} for j in range(joints)]
        doc["scenes"][0]["nodes"] += list(range(1, joints + 1))
        doc["skins"] = [{"joints": list(range(1, joints + 1))}]
    doc["buffers"] = [{"byteLength": len(body)}]
    text = json.dumps(doc, separators=(",", ":")).encode()
    text += b" " * (-len(text) % 4)
    (ASSETS / name).write_bytes(
        struct.pack("<4sII", b"glTF", 2, 12 + 8 + len(text) + 8 + len(body))
        + struct.pack("<I4s", len(text), b"JSON") + text + struct.pack("<I4s", len(body), b"BIN\0") + body)


def picture(name, side, opacity):
    """White, `opacity(x, y)` strong, with x and y from -1 to 1."""
    rows = b""
    for y in range(side):
        rows += b"\0"
        for x in range(side):
            a = opacity((x + 0.5) / side * 2 - 1, (y + 0.5) / side * 2 - 1)
            rows += bytes((255, 255, 255, round(255 * min(max(a, 0.0), 1.0))))

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    (ASSETS / name).write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">2I5B", side, side, 8, 6, 0, 0, 0))
                                + chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))


def missile():
    """A small dart along +X."""
    length, r = 0.5, 0.08
    corners = [(0.0, r, 0.0), (0.0, 0.0, r), (0.0, -r, 0.0), (0.0, 0.0, -r)]
    points = [(length, 0.0, 0.0), *corners, (-0.15, 0.0, 0.0)]
    faces = []
    for i in range(4):
        a, b = 1 + i, 1 + (i + 1) % 4
        faces += [(0, a, b), (5, b, a)]
    write("missile.glb", [{"points": points, "faces": faces, "colour": [1.0, 0.45, 0.1, 1.0]}])


def marker():
    """Two rings across +X, the outer of radius 0.8, with a pair of ticks out to 1 on each side."""
    points, faces = [], []

    def at(radius, degrees):
        points.append((0.0, radius * math.cos(math.radians(degrees)), radius * math.sin(math.radians(degrees))))
        return len(points) - 1

    def arc(inner, outer, angles):
        steps = [(at(inner, a), at(outer, a)) for a in angles]
        for (a, b), (c, d) in zip(steps, steps[1:]):
            faces.extend([(a, b, d), (a, d, c)])

    arc(0.62, 0.70, range(0, 361, 10))
    arc(0.77, 0.80, range(0, 361, 10))
    for side in range(0, 360, 90):
        for tick in (side - 6, side + 6):
            arc(0.80, 1.00, (tick - 1.5, tick + 1.5))
    write("marker.glb", [{"points": points, "faces": faces, "colour": [1.0, 1.0, 1.0, 1.0]}])


def ball():
    """A white ball of radius 1, plain enough to be a mark: where a rift is until it has its own look."""
    around, down = 16, 8
    points = [(math.sin(math.pi * i / down) * math.cos(2 * math.pi * j / around),
               math.sin(math.pi * i / down) * math.sin(2 * math.pi * j / around),
               math.cos(math.pi * i / down)) for i in range(down + 1) for j in range(around)]
    faces = []
    for i in range(down):
        for j in range(around):
            a, b = i * around + j, i * around + (j + 1) % around
            faces += [(a, a + around, b + around)] if i < down - 1 else []
            faces += [(a, b + around, b)] if i > 0 else []
    write("ball.glb", [{"points": points, "faces": faces, "colour": [1.0, 1.0, 1.0, 1.0]}])


def glow(name, colour):
    """RAC3's glow behind a missile (func_L01_00409B08): three squares across +X, each half as wide as the last."""
    red, green, blue = colour
    parts = []
    for half, layer in ((2.0, [red / 2, green / 2, blue / 2, 0.58]), (1.0, [red, green, blue, 1.0]),
                        (0.5, [1.0, 1.0, 1.0, 1.0])):
        parts.append({"points": [(0.0, y * half, z * half) for y, z in ((-1, -1), (-1, 1), (1, -1), (1, 1))],
                      "uvs": [(0, 0), (0, 1), (1, 0), (1, 1)], "faces": [(0, 1, 3), (0, 3, 2)], "colour": layer})
    write(name, parts, "glow.png")


def ribbon():
    """RAC3's ribbon behind a missile (func_L01_003DE510). It goes through 4 joints, 2 wide across Y at each, with
    another of twice that width and half as strong over it. It fades out at both ends."""
    parts = []
    for half, strength in ((1.0, 1.0), (2.0, 0.5)):
        points, uvs, colours, joint = [], [], [], []
        for j in range(4):
            for side in (-1, 1):
                points.append((0.0, side * half, 0.0))
                uvs.append((j / 3, (side + 1) / 2))
                colours.append((1.0, 1.0, 1.0, strength if j in (1, 2) else 0.0))
                joint.append(j)
        faces = [f for j in range(0, 6, 2) for f in ((j, j + 1, j + 3), (j, j + 3, j + 2))]
        parts.append({"points": points, "uvs": uvs, "colours": colours, "joint": joint, "faces": faces,
                      "colour": [2.0, 0.375, 0.125, 1.0]})
    write("ribbon.glb", parts, "band.png", joints=4)


def ray():
    """RAC3's ray (func_L01_0040A8C0): flat along +X, 1 long, a tenth wider at its end, where it fades out in red."""
    write("ray.glb", [{
        "points": [(0.0, -0.3, 0.0), (0.0, 0.3, 0.0), (1.0, -0.33, 0.0), (1.0, 0.33, 0.0)],
        "uvs": [(0, 0), (0, 1), (1, 0), (1, 1)],
        "colours": [(1.0, 1.0, 1.0, 1.0)] * 2 + [(1.0, 0.0, 0.0, 0.0)] * 2,
        "faces": [(0, 2, 3), (0, 3, 1)], "colour": [1.0, 1.0, 1.0, 1.0]}], "streak.png")


def pictures():
    picture("glow.png", 32, lambda x, y: max(0.0, 1.0 - math.hypot(x, y)) ** 1.5)
    picture("band.png", 32, lambda x, y: max(0.0, 1.0 - abs(y)) ** 1.5)
    picture("streak.png", 32, lambda x, y: max(0.0, 1.0 - abs(y) * (1.35 + 0.25 * math.sin(x * math.pi))))


missile()
marker()
ball()
glow("glow_blue.glb", (0.25, 0.5, 1.0))    # 0x804020, V1's
glow("glow_orange.glb", (2.0, 0.5, 0.25))  # 0x2040FF, from V2 on
ribbon()
ray()
pictures()
