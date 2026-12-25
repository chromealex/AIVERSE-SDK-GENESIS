#!/usr/bin/env python3
"""The rings of Jupiter for the AIVERSE viewer: jupiter/rings.png, one row from 1.40 to 2.56 radii (71492 km).

    python3 tools/solar/jupiter_rings.py [--out examples/solar]

Colour, and in alpha the light that passes straight down. Radii and optical depths: de Pater, Showalter, Hamilton et al. 2017,
https://arxiv.org/abs/1707.00806. The true depth is a few millionths, so the picture holds it BOOST times over; `drawn` of
ringsOf() in examples/world/Rings.h is the same number and gives the blocks their true rarity. The gossamer ring of Amalthea
gets one step of the picture, 2.4 times more than its share. The thick cloud of the halo is not here: Rings.h walks through it.
"""
import argparse, pathlib
import numpy as np
from PIL import Image

KM, INNER, OUTER, BOOST = 71492, 1.40, 2.56, 1.6e4


def picture(n=4096):
    r = (INNER + (np.arange(n) + .5) / n * (OUTER - INNER)) * KM; step = lambda a, b: np.clip((r - a) / (b - a), 0, 1) ** 2 * (3 - 2 * np.clip((r - a) / (b - a), 0, 1))
    main = step(122000, 123500) * (1 - step(128900, 129130)) * (3.6e-6 + 2.4e-6 * step(124500, 127200) + 2.2e-6 * step(128150, 128300))
    main *= 1 - .45 * np.exp(-((r - 127980) / 130) ** 2) - .25 * np.exp(-((r - 128980) / 40) ** 2)        # lanes swept by Metis and Adrastea
    halo = step(100500, 116000) * (1 - step(121500, 122600)) * .6e-6; tau = (main + halo) * BOOST
    tau = np.maximum(tau, np.where((r > 122400) & (r < 181350), 1 / 255, 0)); out = np.empty((1, n, 4)); out[..., :3] = (.42, .33, .26); out[..., 3] = np.exp(-tau)
    return Image.fromarray((out * 255 + .5).astype(np.uint8))


if __name__ == "__main__":
    p = argparse.ArgumentParser(); p.add_argument("--out", type=pathlib.Path, default=pathlib.Path("examples/solar")); o = p.parse_args()
    picture().save(o.out / "jupiter" / "rings.png")
