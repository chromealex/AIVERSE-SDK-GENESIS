#!/usr/bin/env python3
"""The canyons of Mars from closer by, for examples/planet/MoonHeights.h: Noctis Labyrinthus, Valles Marineris and the chaos at its eastern end.

    python3 tools/mars/canyons.py OUT       # after heights.py and tones.py, into their list and a file of its own; eight minutes, needs numpy, scipy and Pillow

heights.bin is as large as a repository takes, so these lie in canyons.bin beside it: heights by the stereo camera HRSC of Mars Express every 232 m, where the
altimeter's stand 1.85 km apart and no gully of a wall is seen, and as many tones by THEMIS (tones.py). The camera itself tells folds apart that are a kilometre wide, the pictures of THEMIS show ten times
finer ones: carve() reads the chutes and the spurs between them from their light and shade. What is wider than three kilometres stays as it was measured. Only the pieces with steep ground are kept: the plains
above the canyons lie as well by the altimeter.
"""
import json
import sys
from pathlib import Path

import numpy as np
from scipy import fft

sys.path[:0] = [str(Path(__file__).resolve().parents[1] / "moon"), str(Path(__file__).resolve().parent)]
from heights import SIZE, squeeze  # noqa: E402  (tools/moon)
from tones import CLOSE, STRIDE, blur, country, warm, whole  # noqa: E402
from usgs import fine_heights  # noqa: E402

RADIUS = 3389500                            # metres
NORTH, SOUTH, WEST, EAST, FINE = 1, -18, -110, -36, 256     # degrees; points a degree
STEP = 2                                    # metres between two heights as they are kept, in units of one metre as all places of heights.py
STEEP, SHARE = .27, .03                     # a slope of fifteen degrees, and how much of a piece must be as steep


LIGHT = (2.0, .1)                           # how the logarithm of the heat grows with the slope to the east and to the south: least squares at Coprates, 46 % of all it shows there


def carve(heights, seen, metres):
    """The heights with what their survey blurs, from the light on the walls: the relief whose slopes give the picture, and none where the picture cannot tell; and where that was, 0..1."""
    def near(a):
        return a - blur(a, 14)              # 3 km
    seen = near(np.roll(seen, 1, 0))        # the mosaic lies a row to the north of the heights
    gy, gx = np.gradient(heights, metres)
    known = LIGHT[0] * near(gx) + LIGHT[1] * near(gy)
    power = known * known                   # the frames differ in contrast: each place is brought to the slopes that are measured there
    power = blur(power, 60) + .3 * float(power.mean())
    left = np.clip(seen / np.clip(blur(seen * known, 60) / power, .4, 2.5) - known, -1.2, 1.2)
    walls = np.clip((blur(np.hypot(gx, gy), 3) - .10) / .18, 0, 1)
    walls = walls * walls * (3 - 2 * walls)
    pad = 64
    a = np.pad((left * walls).astype(np.float32), pad, mode="reflect")
    fy, fx = fft.fftfreq(a.shape[0]).astype(np.float32)[:, None] * 2 * np.pi / metres, fft.rfftfreq(a.shape[1]).astype(np.float32)[None] * 2 * np.pi / metres
    slope = LIGHT[0] * fx + LIGHT[1] * fy
    # A fold that runs along the light is not seen in it: the less a wave shows, the less of it is taken.
    a = fft.irfft2(fft.rfft2(a, workers=4) * (-1j * slope / (slope * slope + .8 * (fx * fx + fy * fy + (2 * np.pi / 6000) ** 2))), s=a.shape, workers=4)
    return heights + a[pad:-pad, pad:-pad] * walls, walls


def part(tone, west, east):
    """Heights and tones of a strip of the box."""
    n, s, w, e = NORTH + 1, SOUTH - 1, west - 1, east + 1
    seen, before = warm(n, s, w, e), fine_heights(n, s, w, e, FINE)
    after, walls = carve(before, seen, np.pi * RADIUS / 180 / FINE)
    print(f"{west}..{east}: carved by {np.std((after - before)[np.abs(after - before) > 1]):.0f} m, at most {np.abs(after - before).max():.0f}")
    return after[FINE:-FINE, FINE:-FINE], country(tone, NORTH, SOUTH, west, east, seen, after, walls)


def main(out):
    listed = json.loads((out / "heights.json").read_text(encoding="utf-8"))
    tone = whole()
    heights, tones = (np.concatenate(a, 1) for a in zip(*(part(tone, w, min(w + 37, EAST)) for w in range(WEST, EAST, 37))))
    corners = []
    gy, gx = np.gradient(heights, np.pi * RADIUS / 180 / FINE)
    steep = np.hypot(gx, gy) > STEEP
    for y in range(0, heights.shape[0] - SIZE + 1, STRIDE):
        for x in range(0, heights.shape[1] - SIZE + 1, STRIDE):
            if steep[y:y + SIZE, x:x + SIZE].mean() > SHARE:
                corners.append((y, x))
    del gy, gx, steep
    blob = bytearray()

    def pieces(a):
        at = [len(blob)]
        for y, x in corners:
            blob.extend(squeeze(np.rint(a[y:y + SIZE, x:x + SIZE])))
            at.append(len(blob))
        return {"file": "canyons.bin", "perDegree": FINE, "corners": [c for y, x in corners for c in ((90 - NORTH) * FINE + y, (WEST + 180) * FINE + x)], "at": at}
    listed["canyons"] = pieces(np.rint(heights / STEP) * STEP)
    before = len(blob)
    listed["tones"]["canyons"] = pieces(tones / CLOSE)
    (out / "canyons.bin").write_bytes(blob)
    (out / "heights.json").write_text(json.dumps(listed, separators=(",", ":")) + "\n", encoding="utf-8")
    print(f"canyons: {len(corners)} pieces, heights {before / 1e6:.1f} MB, tones {(len(blob) - before) / 1e6:.1f} MB")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    main(Path(sys.argv[1]))
