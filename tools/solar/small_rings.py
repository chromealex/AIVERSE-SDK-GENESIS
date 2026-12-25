#!/usr/bin/env python3
"""The rings of Haumea, Quaoar and Chariklo for the AIVERSE viewer: <id>/rings.png, colour, and in alpha the light that passes straight down.

    python3 tools/solar/small_rings.py [--out examples/solar]

Nobody has seen them: stars went out behind them. Measured are radii, widths and optical depths:
  Haumea    Ortiz et al. 2017, Nature 550, 219: 2287 km, 70 km wide, half of the light held back at 13.8 degrees to the ring, I/F about .09
  Quaoar    Pereira et al. 2023, A&A 673, L4: Q1R at 4057 km, a dense arc (Lorentzian, 5 km wide, depth .4) and 80-100 km of depth .003 elsewhere;
            Q2R at 2520 km, 10 km wide, depth .004. The arc is between 18 and 72 degrees long with a chance of 70 %: 45 here
  Chariklo  Morgado et al. 2021, A&A 652, A141; Braga-Ribas et al. 2014, Nature 508, 72: C1R at 385.9 km, 4.8-9.1 km wide, depth .4; C2R at 399.8 km,
            equivalent width .117 km, not more than 1 km wide
The faint parts of Quaoar's rings hold FAINT times their true depth, or nobody would see them; no blocks are met there (rocksFrom of ringsOf(),
examples/world/Rings.h). Colours are drawn: grey for ice of Haumea, darker and redder for the other two.
"""
import argparse, json, math, pathlib
import numpy as np
from PIL import Image

FAINT = 10
# edges of the picture, km; rows round the ring; colour
SETS = {"haumea": (2230, 2345, 1, (.46, .46, .47)), "quaoar": (2480, 4160, 256, (.34, .29, .25)), "chariklo": (379, 402, 256, (.30, .28, .26))}


def soft(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def band(r, at, wide, edge): return soft(at - wide / 2 - edge, at - wide / 2 + edge, r) * (1 - soft(at + wide / 2 - edge, at + wide / 2 + edge, r))


def depth(k, r, turn):
    """Optical depth straight down; r: km, turn: 0..1 round the ring."""
    if k == "haumea": return band(r, 2287, 70, 3) * -math.log(.5) * math.sin(math.radians(13.8))
    if k == "chariklo":     # the width goes between its two measured ends once or twice round the ring, how often nobody knows
        wide = 6.95 + 2.15 * np.sin(4 * np.pi * turn); return band(r, 385.9, wide, .15) * .4 * 6.95 / wide + band(r, 399.8, 1, .08) * .117
    from_middle = np.abs(turn - .5) * 360; arc = 1 - soft(20, 25, from_middle)
    return np.maximum(arc * .4 / (1 + ((r - 4057.2) / 2.5) ** 2) * band(r, 4057.2, 60, 8), FAINT * np.maximum(band(r, 4057.2, 90, 6) * .003, band(r, 2520, 10, 1.5) * .004))


def picture(k, n=4096):
    inner, outer, rows, tint = SETS[k]; r = inner + (np.arange(n)[None] + .5) / n * (outer - inner); turn = (np.arange(rows)[:, None] + .5) / rows
    tau = np.broadcast_to(depth(k, r, turn), (rows, n)); out = np.empty((rows, n, 4)); out[..., :3] = tint; out[..., 3] = np.exp(-tau); return Image.fromarray((out * 255 + .5).astype(np.uint8))


if __name__ == "__main__":
    p = argparse.ArgumentParser(); p.add_argument("--out", type=pathlib.Path, default=pathlib.Path("examples/solar")); o = p.parse_args()
    for k in SETS: (o.out / k).mkdir(exist_ok=True); picture(k).save(o.out / k / "rings.png"); print(k, (o.out / k / "rings.png").stat().st_size, "bytes")
