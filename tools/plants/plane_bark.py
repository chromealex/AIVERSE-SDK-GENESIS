#!/usr/bin/env python3
"""The bark of a plane tree for the forest: plates that fall and leave pale and olive patches.

    python3 tools/plants/plane_bark.py examples/atlas/plants/bark-plane.webp      # needs numpy and Pillow

Brightness in red, x and y of the relief in green and blue, as pack.py writes a bark. The picture repeats at its edges.
"""
import sys
import numpy as np
from PIL import Image

N, rng = 512, np.random.default_rng(7)


def cloud(wide, tall):
    """Soft noise that repeats, its spots so many pixels wide and tall; mean 0, spread 1."""
    f = np.fft.fft2(rng.standard_normal((N, N)))
    y, x = np.meshgrid(np.fft.fftfreq(N), np.fft.fftfreq(N), indexing="ij")
    a = np.fft.ifft2(f * np.exp(-2 * (np.pi * .5) ** 2 * ((x * wide) ** 2 + (y * tall) ** 2))).real
    return (a - a.mean()) / a.std()


ragged = cloud(6, 7) * .16
high, bright = np.zeros((N, N)), np.full((N, N), .80)                # the youngest bark: cream
for level, (wide, tall, rare, tone) in enumerate([(60, 84, -.35, .69), (46, 62, .15, .56), (34, 46, .75, .45)]):
    plate = np.clip((cloud(wide, tall) + ragged - rare) * 9, 0, 1)      # older plates lie over it, each darker
    bright += (tone - bright) * plate
    high += plate * (1.2 + .5 * level)
fine = cloud(2, 3)
bright = bright * (1 + .035 * fine + .05 * cloud(14, 5))
high += .10 * fine
slope = lambda axis: np.clip((np.roll(high, 1, axis) - np.roll(high, -1, axis)) * .8, -.8, .8) * .5 + .5
out = np.dstack([np.clip(bright, 0, 1), slope(1), slope(0)])
Image.fromarray((out * 255).round().astype(np.uint8)).save(sys.argv[1], quality=80, method=6)
