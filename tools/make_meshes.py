#!/usr/bin/env python3
"""Writes our own meshes and pictures into assets/: the missile, the marks, the glows, the ribbon and the ray.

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


def mine():
    """A ball of radius 0.8 with a spike on each of its six sides out to 1."""
    points, faces = [], []
    for k in range(5):
        tilt = math.radians(-90 + 45 * k)
        points += [(0.8 * math.cos(tilt) * math.cos(math.radians(45 * i)), 0.8 * math.cos(tilt) * math.sin(math.radians(45 * i)),
                    0.8 * math.sin(tilt)) for i in range(8)]
    for k in range(4):
        for i in range(8):
            a, b, c, d = k * 8 + i, k * 8 + (i + 1) % 8, k * 8 + 8 + i, k * 8 + 8 + (i + 1) % 8
            faces += [(a, b, d), (a, d, c)]
    tips, sides = [], []
    for axis in range(3):
        for way in (-1, 1):
            def at(out, u, v):
                p = [0.0, 0.0, 0.0]
                p[axis], p[(axis + 1) % 3], p[(axis + 2) % 3] = way * out, u, v
                return tuple(p)
            first = len(tips)
            tips += [at(1.0, 0.0, 0.0), at(0.7, 0.2, 0.2), at(0.7, -0.2, 0.2), at(0.7, -0.2, -0.2), at(0.7, 0.2, -0.2)]
            sides += [(first, first + 1 + i, first + 1 + (i + 1) % 4) for i in range(4)]
    write("mine.glb", [{"points": points, "faces": faces, "colour": [0.25, 0.27, 0.32, 1.0]},
                       {"points": tips, "faces": sides, "colour": [1.0, 0.35, 0.05, 1.0]}])


def crate():
    """A box that stands on its origin, a unit long each way, with a frame around each side."""
    parts = []
    for half, points_colour, faces_out in ((0.47, [0.62, 0.42, 0.2, 1.0], None), (0.5, [0.36, 0.22, 0.1, 1.0], 0.38)):
        points, faces = [], []
        for axis in range(3):
            for way in (-1, 1):
                def at(a, b, axis=axis, way=way, half=half):
                    p = [0.0, 0.0, 0.0]
                    p[axis], p[(axis + 1) % 3], p[(axis + 2) % 3] = way * half, a, b
                    return (p[0], p[1], p[2] + 0.5)
                first = len(points)
                corners = ((-1, -1), (1, -1), (1, 1), (-1, 1))
                points += [at(a * half, b * half) for a, b in corners]
                if faces_out is None:
                    faces += [(first, first + 1, first + 2), (first, first + 2, first + 3)]
                    continue
                points += [at(a * faces_out, b * faces_out) for a, b in corners]
                for i in range(4):
                    j = (i + 1) % 4
                    faces += [(first + i, first + j, first + 4 + j), (first + i, first + 4 + j, first + 4 + i)]
        parts.append({"points": points, "faces": faces, "colour": points_colour})
    write("suck_crate.glb", parts)


def charge():
    """A ball of radius 0.94 with a band around its middle out to 1."""
    def turned(profile):
        points = [(out * math.cos(math.radians(30 * i)), out * math.sin(math.radians(30 * i)), high)
                  for out, high in profile for i in range(12)]
        faces = []
        for k in range(len(profile) - 1):
            for i in range(12):
                a, b, c, d = k * 12 + i, k * 12 + (i + 1) % 12, k * 12 + 12 + i, k * 12 + 12 + (i + 1) % 12
                faces += [(a, b, d), (a, d, c)]
        return points, faces
    ball = [(0.94 * math.cos(math.radians(t)), 0.94 * math.sin(math.radians(t))) for t in range(-90, 91, 30)]
    (points, faces), (rim, band) = turned(ball), turned([(0.9, -0.2), (1.0, -0.16), (1.0, 0.16), (0.9, 0.2)])
    write("nitro_charge.glb", [{"points": points, "faces": faces, "colour": [0.55, 0.57, 0.62, 1.0]},
                               {"points": rim, "faces": band, "colour": [1.0, 0.35, 0.05, 1.0]}])


def blob():
    """A lumpy ball of radius about 1: what the Infector shoots."""
    points, faces = [], []
    for t in range(-90, 91, 30):
        for i in range(12):
            up, turn = math.radians(t), math.radians(30 * i)
            out = 0.9 + 0.1 * math.sin(3 * turn + 2 * up) * math.cos(2 * up)
            points.append((out * math.cos(up) * math.cos(turn), out * math.cos(up) * math.sin(turn), out * math.sin(up)))
    for k in range(6):
        for i in range(12):
            a, b, c, d = k * 12 + i, k * 12 + (i + 1) % 12, k * 12 + 12 + i, k * 12 + 12 + (i + 1) % 12
            faces += [(a, b, d), (a, d, c)]
    write("infector_blob.glb", [{"points": points, "faces": faces, "colour": [0.5, 0.8, 0.05, 1.0]}])


def turned_along(points_along, sides=8):
    """Points and faces of a round body along a line: (place on the line, radius) from one end to the other, for +X."""
    points = [(x, r * math.cos(2 * math.pi * i / sides), r * math.sin(2 * math.pi * i / sides)) for x, r in points_along for i in range(sides)]
    faces = []
    for k in range(len(points_along) - 1):
        for i in range(sides):
            a, b, c, d = k * sides + i, k * sides + (i + 1) % sides, (k + 1) * sides + i, (k + 1) * sides + (i + 1) % sides
            faces += [(a, b, d), (a, d, c)]
    return points, faces


def whip():
    """The Plasma Whip's handle, from behind the hand to where the whip leaves it, and one link, 0.19 long."""
    end, start = (0.2816, -0.1394, -0.0567), (-0.2, 0.08, 0.03)
    along = [b - a for a, b in zip(start, end)]
    size = math.sqrt(sum(v * v for v in along))
    x = [v / size for v in along]
    y = [-x[1] / math.hypot(x[0], x[1]), x[0] / math.hypot(x[0], x[1]), 0.0]
    z = [x[1] * y[2] - x[2] * y[1], x[2] * y[0] - x[0] * y[2], x[0] * y[1] - x[1] * y[0]]

    def placed(profile):
        points, faces = turned_along(profile)
        return [tuple(start[i] + p[0] * size * x[i] + p[1] * y[i] + p[2] * z[i] for i in range(3)) for p in points], faces

    grip, grip_faces = placed([(0, 0), (0, 0.035), (0.05, 0.045), (0.6, 0.035), (0.68, 0.04), (0.68, 0)])
    head, head_faces = placed([(0.66, 0.03), (0.72, 0.075), (0.8, 0.075), (0.86, 0.045), (1, 0.03), (1, 0)])
    write("whip_handle.glb", [{"points": grip, "faces": grip_faces, "colour": [0.2, 0.2, 0.24, 1.0]},
                              {"points": head, "faces": head_faces, "colour": [0.45, 0.25, 0.7, 1.0]}])
    link, link_faces = turned_along([(0, 0), (0.04, 0.03), (0.12, 0.02), (0.19, 0)], 6)
    write("whip_link.glb", [{"points": link, "faces": link_faces, "colour": [0.7, 0.7, 0.7, 1.0]}])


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


def box(low, high, colour):
    """A box between two corners."""
    points = [(x, y, z) for x in (low[0], high[0]) for y in (low[1], high[1]) for z in (low[2], high[2])]
    quads = ((0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3))
    return {"points": points, "faces": [f for a, b, c, d in quads for f in ((a, b, c), (a, c, d))], "colour": colour}


def spun(rings, colour, axis=2, sides=10, centre=(0.0, 0.0, 0.0)):
    """A solid of (place along the axis, radius) rings about `axis`."""
    points, faces = [], []
    for along, radius in rings:
        for s in range(sides):
            a = 2 * math.pi * s / sides
            p = [radius * math.cos(a), radius * math.sin(a)]
            p.insert(axis, along)
            points.append(tuple(c + o for c, o in zip(p, centre)))
    for r in range(len(rings) - 1):
        for s in range(sides):
            a, b = r * sides + s, r * sides + (s + 1) % sides
            faces += [(a, b, b + sides), (a, b + sides, a + sides)]
    return {"points": points, "faces": faces, "colour": colour}


def agents():
    """The Agents of Doom's: a square little robot on two skids, bare, with a gun and with two launchers, the pod it comes
    out of and its rocket. All stand on the ground at 0, face +X and are in units."""
    steel, dark, lamp, brass = [0.55, 0.6, 0.68, 1.0], [0.16, 0.17, 0.2, 1.0], [0.3, 0.8, 1.6, 1.0], [0.75, 0.5, 0.2, 1.0]
    bare = [box((-0.12, -0.14, 0.0), (0.14, -0.06, 0.05), dark), box((-0.12, 0.06, 0.0), (0.14, 0.14, 0.05), dark),
            box((-0.03, -0.12, 0.05), (0.03, -0.08, 0.16), dark), box((-0.03, 0.08, 0.05), (0.03, 0.12, 0.16), dark),
            box((-0.1, -0.14, 0.15), (0.1, 0.14, 0.3), steel), box((-0.08, -0.11, 0.32), (0.11, 0.11, 0.48), steel),
            box((0.11, -0.085, 0.37), (0.125, 0.085, 0.43), lamp), box((-0.16, -0.09, 0.16), (-0.1, 0.09, 0.34), brass)]
    write("agents_agent.glb", bare)
    write("agents_agent_gun.glb", bare + [box((-0.05, -0.2, 0.26), (0.03, -0.14, 0.32), dark),
                                          spun([(0.0, 0.0), (0.0, 0.035), (0.24, 0.025), (0.24, 0.0)], brass, 0, 8, (0.0, -0.18, 0.3))])
    tubes = [spun([(-0.12, 0.0), (-0.12, 0.05), (0.12, 0.05), (0.08, 0.035), (0.08, 0.0)], brass, 0, 8, (0.0, side * 0.2, 0.45)) for side in (-1, 1)]
    write("agents_agent_rockets.glb", bare + tubes + [box((-0.04, -0.2, 0.38), (0.02, 0.2, 0.42), dark)])
    write("agents_pod.glb", [spun([(-0.16, 0.0), (-0.16, 0.1), (-0.07, 0.19), (-0.03, 0.19)], steel), spun([(-0.03, 0.17), (0.03, 0.17)], lamp),
                             spun([(0.03, 0.19), (0.07, 0.19), (0.16, 0.1), (0.16, 0.0)], steel)])
    # Worn on the right hand: the fingers at -y, its top at +z.
    write("agents_glove.glb", [spun([(0.16, 0.0), (0.16, 0.13), (-0.02, 0.1), (-0.04, 0.0)], steel, 1, 12), box((-0.08, -0.16, -0.05), (0.08, 0.0, 0.05), dark),
                               box((-0.075, -0.26, -0.04), (-0.03, -0.16, 0.03), brass), box((-0.022, -0.28, -0.04), (0.022, -0.16, 0.03), brass),
                               box((0.03, -0.26, -0.04), (0.075, -0.16, 0.03), brass), box((0.08, -0.14, -0.04), (0.14, -0.05, 0.02), brass),
                               spun([(0.09, 0.07), (0.13, 0.07), (0.15, 0.03), (0.15, 0.0)], lamp, 2, 10, (0.0, 0.06, 0.0))])
    write("agents_rocket.glb", [spun([(-0.2, 0.0), (-0.2, 0.05), (0.12, 0.05)], steel, 0, 8), spun([(0.12, 0.05), (0.3, 0.0)], brass, 0, 8),
                                box((-0.2, -0.12, -0.005), (-0.1, 0.12, 0.005), brass), box((-0.2, -0.005, -0.12), (-0.1, 0.005, 0.12), brass)])


def shields():
    """The Holo Shield Glove's: the glove, worn as the agents' and with a lamp on its back, and a thin oval plate out of
    +X, as wide in every direction as RAC3's before its axes stretch it."""
    steel, dark, blue, lamp = [0.5, 0.56, 0.7, 1.0], [0.15, 0.16, 0.22, 1.0], [0.16, 0.3, 0.75, 1.0], [0.5, 1.0, 2.0, 1.0]
    write("holo_glove.glb", [spun([(0.15, 0.0), (0.15, 0.14), (-0.02, 0.11), (-0.05, 0.0)], blue, 1, 12), box((-0.09, -0.24, -0.05), (0.12, 0.0, 0.05), steel),
                             box((-0.095, -0.4, -0.04), (-0.055, -0.24, 0.03), dark), box((-0.04, -0.45, -0.04), (0.0, -0.24, 0.03), dark),
                             box((0.02, -0.45, -0.04), (0.06, -0.24, 0.03), dark), box((0.08, -0.42, -0.04), (0.12, -0.24, 0.03), dark),
                             box((0.12, -0.27, -0.05), (0.17, -0.12, 0.02), dark),
                             spun([(0.05, 0.09), (0.08, 0.09), (0.1, 0.04), (0.1, 0.0)], lamp, 2, 10, (0.015, -0.12, 0.0))])
    write("holo_shield.glb", [spun([(-0.02, 0.0), (-0.02, 1.0), (0.0, 1.06), (0.02, 1.0), (0.02, 0.0)], [0.6, 0.8, 1.6, 1.0], 0, 24)])


def ducks():
    """The Qwack-O-Ray's: its ducks, V4's with a red band on its head and V5's burning one, an egg, and a feather that lies
    flat. All face +X and are in units. The ducks stand on the ground at 0."""
    dark = [0.05, 0.05, 0.06, 1.0]

    def duck(body, wing, bill, more=()):
        return [spun([(-0.36, 0.0), (-0.33, 0.05), (-0.2, 0.17), (0.0, 0.22), (0.14, 0.17), (0.2, 0.0)], body, 0, 12, (0.0, 0.0, 0.27)),
                spun([(0.34, 0.08), (0.42, 0.1), (0.48, 0.15), (0.57, 0.16), (0.65, 0.12), (0.69, 0.0)], body, 2, 12, (0.14, 0.0, 0.0)),
                box((0.27, -0.07, 0.5), (0.41, 0.07, 0.55), bill), box((-0.18, -0.245, 0.24), (0.1, -0.19, 0.36), wing), box((-0.18, 0.19, 0.24), (0.1, 0.245, 0.36), wing),
                box((0.24, -0.12, 0.57), (0.29, -0.07, 0.62), dark), box((0.24, 0.07, 0.57), (0.29, 0.12, 0.62), dark),
                box((-0.04, -0.13, 0.0), (0.14, -0.03, 0.03), bill), box((-0.04, 0.03, 0.0), (0.14, 0.13, 0.03), bill),
                box((-0.01, -0.095, 0.03), (0.02, -0.065, 0.12), bill), box((-0.01, 0.065, 0.03), (0.02, 0.095, 0.12), bill), *more]

    yellow, orange = [1.0, 0.82, 0.12, 1.0], [1.0, 0.45, 0.05, 1.0]
    write("qwack_duck.glb", duck(yellow, [0.9, 0.66, 0.06, 1.0], orange))
    write("qwack_duck_v4.glb", duck(yellow, [0.9, 0.66, 0.06, 1.0], orange, [spun([(0.6, 0.145), (0.6, 0.16), (0.64, 0.14), (0.64, 0.12)], [0.85, 0.06, 0.05, 1.0], 2, 12, (0.14, 0.0, 0.0))]))
    write("qwack_duck_v5.glb", duck([1.5, 0.4, 0.06, 1.0], [1.8, 0.9, 0.15, 1.0], [0.3, 0.06, 0.03, 1.0]))
    write("qwack_egg.glb", [spun([(-0.1, 0.0), (-0.085, 0.045), (-0.03, 0.075), (0.03, 0.065), (0.09, 0.035), (0.11, 0.0)], [0.95, 0.93, 0.85, 1.0], 2, 10)])
    outline = [(-0.1, 0.03), (-0.05, 0.045), (0.03, 0.045), (0.09, 0.03), (0.13, 0.0)]
    points = [(-0.17, 0.0, 0.0)] + [(x, side * y, 0.012 if y else 0.0) for x, y in outline for side in (-1, 1)]
    write("qwack_feather.glb", [{"points": points, "colour": [0.9, 0.9, 0.9, 1.0],
                                 "faces": [(0, 1, 2)] + [f for i in range(1, 8, 2) for f in ((i, i + 2, i + 3), (i, i + 3, i + 1))]}])


def pictures():
    picture("glow.png", 32, lambda x, y: max(0.0, 1.0 - math.hypot(x, y)) ** 1.5)
    picture("band.png", 32, lambda x, y: max(0.0, 1.0 - abs(y)) ** 1.5)
    picture("streak.png", 32, lambda x, y: max(0.0, 1.0 - abs(y) * (1.35 + 0.25 * math.sin(x * math.pi))))


missile()
mine()
blob()
whip()
charge()
crate()
agents()
shields()
ducks()
marker()
glow("glow_blue.glb", (0.25, 0.5, 1.0))    # 0x804020, V1's
glow("glow_orange.glb", (2.0, 0.5, 0.25))  # 0x2040FF, from V2 on
ribbon()
ray()
pictures()
