#!/usr/bin/env python3
"""Writes our own plain, untextured meshes: assets/missile.glb and assets/marker.glb."""
import json
import math
import struct
from pathlib import Path


def write(name, points, faces, colour):
    index = struct.pack(f"<{len(faces) * 3}H", *[i for f in faces for i in f])
    position = struct.pack(f"<{len(points) * 3}f", *[c for p in points for c in p])
    body = position + index
    doc = {
        "asset": {"version": "2.0", "generator": "rac3-weapon-backport"},
        "scene": 0, "scenes": [{"nodes": [0]}], "nodes": [{"mesh": 0}],
        "meshes": [{"primitives": [{"attributes": {"POSITION": 0}, "indices": 1, "material": 0}]}],
        "materials": [{"doubleSided": True, "pbrMetallicRoughness": {
            "baseColorFactor": colour, "metallicFactor": 0, "roughnessFactor": 1}}],
        "accessors": [
            {"bufferView": 0, "componentType": 5126, "count": len(points), "type": "VEC3",
             "min": [min(p[i] for p in points) for i in range(3)], "max": [max(p[i] for p in points) for i in range(3)]},
            {"bufferView": 1, "componentType": 5123, "count": len(faces) * 3, "type": "SCALAR"}],
        "bufferViews": [{"buffer": 0, "byteOffset": 0, "byteLength": len(position)},
                        {"buffer": 0, "byteOffset": len(position), "byteLength": len(index)}],
        "buffers": [{"byteLength": len(body)}],
    }
    text = json.dumps(doc, separators=(",", ":")).encode()
    text += b" " * (-len(text) % 4)
    body += b"\0" * (-len(body) % 4)
    out = Path(__file__).resolve().parent.parent / "assets" / name
    out.write_bytes(struct.pack("<4sII", b"glTF", 2, 12 + 8 + len(text) + 8 + len(body))
                    + struct.pack("<I4s", len(text), b"JSON") + text + struct.pack("<I4s", len(body), b"BIN\0") + body)


def missile():
    """A small dart along +X."""
    length, r = 0.5, 0.08
    corners = [(0.0, r, 0.0), (0.0, 0.0, r), (0.0, -r, 0.0), (0.0, 0.0, -r)]
    points = [(length, 0.0, 0.0), *corners, (-0.15, 0.0, 0.0)]
    faces = []
    for i in range(4):
        a, b = 1 + i, 1 + (i + 1) % 4
        faces += [(0, a, b), (5, b, a)]
    write("missile.glb", points, faces, [1.0, 0.45, 0.1, 1.0])


def marker():
    """Four arcs of a ring of radius 1 across +X, each with a tooth pointing in."""
    points, faces = [], []

    def at(radius, degrees):
        points.append((0.0, radius * math.cos(math.radians(degrees)), radius * math.sin(math.radians(degrees))))
        return len(points) - 1

    for quarter in range(4):
        steps = [(at(0.85, a), at(1.0, a)) for a in range(quarter * 90 - 30, quarter * 90 + 31, 10)]
        for (a, b), (c, d) in zip(steps, steps[1:]):
            faces += [(a, b, d), (a, d, c)]
        faces.append((at(0.85, quarter * 90 - 10), at(0.85, quarter * 90 + 10), at(0.55, quarter * 90)))
    write("marker.glb", points, faces, [1.0, 1.0, 1.0, 1.0])


missile()
marker()
