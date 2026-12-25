#!/usr/bin/env python3
"""Unpacks the measured heights of the Moon or Mars and hands them to the test: planet_moon_heights.py TEST FOLDER [mars]"""
import json
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

test, folder = sys.argv[1], Path(sys.argv[2])
listed = json.loads((folder / "heights.json").read_text(encoding="utf-8"))
files, ends, pieces = {}, {}, []            # the pieces in the order of MoonHeights.h, each list from where the one before it in its file ends
for part in (listed, listed.get("tones", {})):
    for more in (part, part.get("closer"), part.get("canyons")):
        if more:
            name, at = more.get("file", "heights.bin"), more["at"]
            if at[0] != ends.get(name, 0):
                sys.exit(f"{name}: a list does not begin where the pieces before it end")
            ends[name] = at[-1]
            files.setdefault(name, (folder / name).read_bytes())
            pieces += [(name, a, b) for a, b in zip(at, at[1:])]
for name, end in ends.items():
    if len(files[name]) != end:
        sys.exit(f"{name} holds {len(files[name])} bytes, the list says {end}")
with tempfile.TemporaryDirectory() as t:
    raw = Path(t) / "pieces.raw"
    with raw.open("wb") as f:
        for name, a, b in pieces:
            f.write(zlib.decompress(files[name][a:b]))
    sys.exit(subprocess.call([test, str(folder / "heights.json"), str(raw), *sys.argv[3:]]))
