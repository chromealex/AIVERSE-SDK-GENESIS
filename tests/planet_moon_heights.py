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
at = listed["at"]
if "tones" in listed:                       # their pieces follow those of the heights
    if listed["tones"]["at"][0] != at[-1]:
        sys.exit("the tones do not begin where the heights end")
    at += listed["tones"]["at"][1:]
packed = (folder / "heights.bin").read_bytes()
if len(packed) != at[-1]:
    sys.exit(f"heights.bin holds {len(packed)} bytes, the list says {at[-1]}")
with tempfile.TemporaryDirectory() as t:
    raw = Path(t) / "pieces.raw"
    with raw.open("wb") as f:
        for a, b in zip(at, at[1:]):
            f.write(zlib.decompress(packed[a:b]))
    sys.exit(subprocess.call([test, str(folder / "heights.json"), str(raw), *sys.argv[3:]]))
