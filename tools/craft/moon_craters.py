#!/usr/bin/env python3
"""Craters of the craft that fell on the Moon: `crater` of examples/craft/moon.json -> examples/craft/moon.tracks.bin.

    python3 tools/craft/moon_craters.py

Run it after a change of moon.json and after route_pack() wrote the routes anew. The format is in examples/planet/Tracks.h.
"""
import json
import math
import struct
from pathlib import Path

CRAFT = Path(__file__).resolve().parents[2] / "examples/craft"
CRATER, DARK = 6, 1024


def tracks():
    old, at, routes = (CRAFT / "moon.tracks.bin").read_bytes(), 4, []
    for _ in range(struct.unpack_from("<I", old)[0]):
        head, _, points = struct.unpack_from("<III", old, at)
        size = 12 + 8 * points
        if head & 255 != CRATER:
            routes.append(old[at:at + size])
        at += size
    for c in json.loads((CRAFT / "moon.json").read_text("utf-8"))["craft"]:
        k = c.get("crater")
        if not k:
            continue
        way, half = math.radians(k["heading"]), max(k["longM"], k["wideM"] + .01) / 2 / 1737400
        lat, lon = c["at"]["lat"], c["at"]["lon"]
        ends = [(lat + s * math.degrees(half * math.cos(way)), lon + s * math.degrees(half * math.sin(way)) / math.cos(math.radians(lat))) for s in (-1, 1)]
        routes.append(struct.pack("<III", CRATER | (DARK if k.get("dark") else 0), round(k["wideM"] * 100) | round(k["deepM"] * 100) << 16, 2) +
                      b"".join(struct.pack("<ii", round(a * 1e7), round((b + 180) % 360 * 1e7 - 180e7)) for a, b in ends))
    return struct.pack("<I", len(routes)) + b"".join(routes), len(routes)


if __name__ == "__main__":
    data, count = tracks()
    (CRAFT / "moon.tracks.bin").write_bytes(data)
    print(f"{count} sections, {len(data)} bytes")
