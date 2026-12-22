#!/usr/bin/env python3
"""Writes assets/missile.glb: our own plain test missile, a small untextured dart along +X."""
import json
import struct
from pathlib import Path

L, R = 0.5, 0.08
corners = [(0.0, R, 0.0), (0.0, 0.0, R), (0.0, -R, 0.0), (0.0, 0.0, -R)]
points = [(L, 0.0, 0.0), *corners, (-0.15, 0.0, 0.0)]
faces = []
for i in range(4):
    a, b = 1 + i, 1 + (i + 1) % 4
    faces += [(0, a, b), (5, b, a)]
index = struct.pack("<24H", *[i for f in faces for i in f])
position = struct.pack("<18f", *[c for p in points for c in p])
body = position + index
doc = {
    "asset": {"version": "2.0", "generator": "rac3-weapon-backport probe"},
    "scene": 0, "scenes": [{"nodes": [0]}], "nodes": [{"mesh": 0}],
    "meshes": [{"primitives": [{"attributes": {"POSITION": 0}, "indices": 1, "material": 0}]}],
    "materials": [{"doubleSided": True, "pbrMetallicRoughness": {
        "baseColorFactor": [1.0, 0.45, 0.1, 1.0], "metallicFactor": 0, "roughnessFactor": 1}}],
    "accessors": [
        {"bufferView": 0, "componentType": 5126, "count": 6, "type": "VEC3",
         "min": [min(p[i] for p in points) for i in range(3)], "max": [max(p[i] for p in points) for i in range(3)]},
        {"bufferView": 1, "componentType": 5123, "count": 24, "type": "SCALAR"}],
    "bufferViews": [{"buffer": 0, "byteOffset": 0, "byteLength": len(position)},
                    {"buffer": 0, "byteOffset": len(position), "byteLength": len(index)}],
    "buffers": [{"byteLength": len(body)}],
}
text = json.dumps(doc, separators=(",", ":")).encode()
text += b" " * (-len(text) % 4)
body += b"\0" * (-len(body) % 4)
out = Path(__file__).resolve().parent.parent / "assets/missile.glb"
out.write_bytes(struct.pack("<4sII", b"glTF", 2, 12 + 8 + len(text) + 8 + len(body))
                + struct.pack("<I4s", len(text), b"JSON") + text + struct.pack("<I4s", len(body), b"BIN\0") + body)
