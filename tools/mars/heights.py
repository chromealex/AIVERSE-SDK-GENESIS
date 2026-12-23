#!/usr/bin/env python3
"""Measured heights of the whole Mars for examples/planet/MoonHeights.h, from the laser altimeter MOLA of Mars Global Surveyor.

    python3 tools/mars/heights.py OUT        # examples/solar/mars/heights; reads 2.1 GB from USGS, a minute, needs numpy

The files are those of tools/moon/heights.py: the whole planet at 32, 16 and 8 points a degree (1.85, 3.7 and 7.4 km), and at
128 (463 m) the landing places of examples/craft/mars.json and COUNTRY, where hills are hardly wider than the coarse mesh.
Olympus Mons lies at 256 (232 m) by the stereo camera HRSC of Mars Express. tones.py adds what the cameras saw to the same files.

Source: MOLA Mission Experiment Gridded Data Record, 463 m, MOLA Team, GSFC/USGS Astrogeology, public domain,
https://astrogeology.usgs.gov/search/map/mars_mgs_mola_dem_463m
and the blend of HRSC and MOLA, 200 m, ESA/DLR/FU Berlin/GSFC/USGS Astrogeology (Fergason, Hare and Laura 2018),
https://astrogeology.usgs.gov/search/map/mars_mgs_mola_mex_hrsc_blended_dem_global_200m
"""
import json
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "moon"))
from heights import SIZE, write  # noqa: E402
from usgs import MOLA, fetch, fine_heights  # noqa: E402

URL, W, H, START = MOLA
STEP, UNIT = 4, 4                           # points of the source in one of ours; metres in one step of a height
FINE = 128                                  # points a degree of the source
STRIDE = SIZE - 56                          # pieces of a country overlap by twice the rim over which MoonHeights.h fades them out
COUNTRY = [(47.5, 36, 12, 63)]              # north, south, west, east: the mesas of Deuteronilus and Protonilus
CLOSE, CLOSER = (26, 12, -141, -127), 256    # Olympus Mons, points a degree
ROOT = Path(__file__).resolve().parents[2]


def boxes():
    out = []
    for north, south, west, east in COUNTRY:
        out += [(y, x) for y in range(int((90 - north) * FINE), int((90 - south) * FINE), STRIDE) for x in range(int((west + 180) * FINE), int((east + 180) * FINE), STRIDE)]
    for c in json.loads((ROOT / "examples/craft/mars.json").read_text(encoding="utf-8"))["craft"]:
        if c.get("at"):
            y, x = int((90 - c["at"]["lat"]) * FINE - SIZE / 2), int(((c["at"]["lon"] + 180) * FINE - SIZE / 2) % W)
            if not any(abs(y - b) < 64 and abs(x - a) < 64 for b, a in out):
                out.append((min(max(y, 0), H - SIZE), x))
    return out


def read(spots):
    whole, row, count = np.zeros((H // STEP, W // STEP), np.float32), STEP * W * 2, 160
    near = np.zeros((len(spots), SIZE, SIZE), np.int16)

    def part(first):
        n = min(count, H // STEP - first)
        data = fetch(URL, START + first * row, n * row)
        a, top = np.frombuffer(data, "<i2").reshape(n * STEP, W), first * STEP
        whole[first:first + n] = a.reshape(n, STEP, W // STEP, STEP).mean((1, 3), dtype=np.float32)
        for k, (y, x) in enumerate(spots):
            lo, hi = max(y, top), min(y + SIZE, top + n * STEP)
            if lo < hi:
                near[k, lo - y:hi - y] = np.take(a[lo - top:hi - top], np.arange(x, x + SIZE) % W, axis=1)
    with ThreadPoolExecutor(12) as pool:
        list(pool.map(part, range(0, H // STEP, count)))
    return whole, near


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    spots = boxes()
    whole, near = read(spots)
    north, south, west, east = CLOSE
    mount = np.rint(fine_heights(north, south, west, east, CLOSER) / 2).astype(np.int16) * 2
    corners = [(y, x) for y in range(0, mount.shape[0] - SIZE + 1, STRIDE) for x in range(0, mount.shape[1] - SIZE + 1, STRIDE)]
    near = np.concatenate([near, [mount[y:y + SIZE, x:x + SIZE] for y, x in corners]])
    per = [FINE] * len(spots) + [CLOSER] * len(corners)
    spots += [((90 - north) * CLOSER + y, (west + 180) * CLOSER + x) for y, x in corners]
    write(whole, near, spots, Path(sys.argv[1]), UNIT, (FINE, 1), "MOLA MEGDR 463 m, MOLA Team, GSFC/USGS; HRSC and MOLA 200 m, ESA/DLR/FU Berlin/GSFC/USGS", {"nearM": 1000, "per": per}, radiusM=3389500)
