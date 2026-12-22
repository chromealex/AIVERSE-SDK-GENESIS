#!/usr/bin/env python3
"""The Milky Way from its north pole, for the site's flights to other stars and the small map beside a planet.

    python3 tools/site/galaxy.py examples/site/galaxy.webp [size]

No picture of our Galaxy from outside exists, so this one is drawn from what is measured from within:
the arms are the log-periodic spirals of Reid et al. 2019 (ApJ 885, 131, table 2: azimuth and radius of the kink,
pitch angle on both sides of it), the distance to the centre is 8.15 kpc, the bar is 4.5 kpc long to each side and
turned 28 degrees from the line to the Sun. Where the arms were not measured they are continued, and knots, dust and
nebulae are drawn. The Sun stands at the bottom, the frame reaches HALF kiloparsecs from the centre.
"""
import sys

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter, zoom

SUN, HALF = 8.15, 18.0
# Kink azimuth, kink radius (kpc), pitch before and after the kink; strength and width (kpc) are by eye
ARMS = {"norma": (18, 4.46, -1.0, 19.5, .75, .30), "scutum-centaurus": (23, 4.91, 14.1, 12.1, 1.0, .36),
        "sagittarius-carina": (24, 6.04, 17.1, 1.0, .75, .34), "local": (9, 8.26, 11.4, 11.4, .55, .30),
        "perseus": (40, 8.87, 10.3, 8.7, 1.0, .42), "outer": (18, 12.24, 3.0, 9.4, .6, .55)}


def clouds(n, rng, first=4, octaves=8, fade=.62):
    """Smooth noise around 0, coarse to fine."""
    out, a = np.zeros((n, n), np.float32), 1.0
    for k in range(octaves):
        m = min(n, first * 2 ** k)
        layer = zoom(rng.standard_normal((m + 3, m + 3)).astype(np.float32), n / m, order=3 if m < n / 2 else 1)[:n, :n]
        out += a * layer
        a *= fade
    return out / out.std()


def main():
    n = int(sys.argv[2]) if len(sys.argv) > 2 else 1536
    rng = np.random.default_rng(1951)
    axis = (np.arange(n) + .5) / n * 2 - 1
    x, y = np.meshgrid(axis * HALF, -axis * HALF)
    warp = [clouds(n, rng, 5, 6) * .16 for _ in "xy"]                 # arms are ragged, not drawn with a compass
    u, v = x + warp[0], y + warp[1]
    r, beta = np.hypot(u, v) + 1e-6, np.degrees(np.arctan2(-u, -v))   # azimuth from the Sun, along the rotation
    arms, lanes = np.zeros((n, n)), np.zeros((n, n))
    slope = lambda pitch: np.tan(np.radians(pitch))
    for name, (kink, radius, before, after, power, width) in ARMS.items():
        for turn in (-720, -360, 0, 360):
            d = beta + turn - kink
            fall = d * slope(np.where(d < 0, before, after))
            if name == "local":                                       # a short spur, it does not go around
                span = np.exp(-(np.clip(np.abs(d - 11) - 25, 0, None) / 18) ** 2)
            else:                                                     # 60 degrees from the kink the measurements end, the mean pitch goes on
                span = 1 / (1 + np.exp((d - 330) / 25)) / (1 + np.exp((-d - 300) / 25))
                over = np.clip(np.abs(d) - 60, 0, None)
                fall = np.where(over > 0, np.sign(d) * (60 * slope(np.where(d < 0, before, after)) + over * slope(11.0)), fall)
            off, w = r - radius * np.exp(-np.radians(fall)), width * (.75 + r / 22)
            arms += power * span * np.exp(-.5 * (off / w) ** 2)
            lanes += power * span * np.exp(-.5 * ((off + w * .95) / (w * .55)) ** 2)   # dust on the inner side
    disc = np.exp(-r / 3.6) * 1 / (1 + np.exp((r - 15.2) / .9))
    edge = 1 / (1 + np.exp((r - 14.6) / 1.1))
    grain, fine = clouds(n, rng, 10, 8, .72), clouds(n, rng, 48, 6, .85)
    knots = np.exp(.55 * grain + .42 * fine)
    arm = arms * np.exp(-r / 7.5) * edge * knots * (1 / (1 + np.exp((3.4 - r) / .45)))
    a = np.radians(28)                                                # the near end of the bar is ahead of the Sun
    along, across = -x * np.sin(a) - y * np.cos(a), x * np.cos(a) - y * np.sin(a)
    bar = np.exp(-((np.abs(along) / 3.4) ** 2.6 + (np.abs(across) / 1.0) ** 2) ** .75 * 1.35)
    bulge = np.exp(-np.hypot(along / 1.5, across / 1.15) * 1.55)
    dust = np.clip(lanes * np.exp(.75 * fine + .55 * grain - .25), 0, 3) * edge * (1 / (1 + np.exp((3.0 - r) / .4)))
    warm, blue, gold = np.array([1, .84, .68]), np.array([.48, .68, 1.0]), np.array([1, .84, .60])
    light = disc[..., None] * warm * 1.05 * (1 + .12 * fine[..., None]) + arm[..., None] * blue * 1.15 + bar[..., None] * gold * 1.0 + bulge[..., None] * np.array([1, .9, .72]) * 2.4
    light *= np.exp(-dust[..., None] * np.array([.55, .80, 1.05]) * .85)
    stars = np.zeros((n, n))                                          # clusters and nebulae sit along the arms
    chance = np.clip(arms, 0, 1.4) * edge * np.exp(-r / 12) * np.clip(knots, 0, 4)
    chance /= chance.sum()
    pick = rng.choice(n * n, 2600, p=chance.ravel())
    pink = np.zeros((n, n))
    pink.flat[pick[:420]] = rng.pareto(2.2, 420) + .4
    stars.flat[pick[420:]] = rng.pareto(2.0, len(pick) - 420) + .3
    s = n / 1536
    light += gaussian_filter(np.minimum(pink, 6), 1.7 * s)[..., None] * np.array([1, .38, .48]) * 1.6 * s * s
    light += gaussian_filter(np.minimum(stars, 6), .9 * s)[..., None] * np.array([.8, .9, 1]) * .9 * s * s
    light *= np.clip((1 - np.hypot(x, y) / HALF) / .10, 0, 1)[..., None]
    out = 1 - np.exp(-light * 2.1)
    out = np.clip(out, 0, 1) ** (1 / 1.75)
    out = np.clip(out - .015, 0, 1)
    Image.fromarray((out * 255 + rng.random((n, n, 1))).clip(0, 255).astype(np.uint8)).save(sys.argv[1], quality=82, method=6)


main()
