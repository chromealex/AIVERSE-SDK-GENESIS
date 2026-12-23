#!/usr/bin/env python3
"""The bark of a baobab for the forest: a smooth grey skin with folds around the trunk, dents and old scars.

    python3 tools/plants/baobab_bark.py examples/atlas/plants/bark-baobab.webp      # needs numpy and Pillow

Brightness in red, x and y of the relief in green and blue, as pack.py writes a bark. The picture repeats at its edges
and stands for 120 cm around and along the trunk.
"""
import sys
import numpy as np
from PIL import Image

N, rng = 512, np.random.default_rng(11)
y, x = np.meshgrid(np.fft.fftfreq(N), np.fft.fftfreq(N), indexing="ij")


def cloud(wide, tall):
    """Soft noise that repeats, its spots so many pixels wide and tall; mean 0, spread 1."""
    a = np.fft.ifft2(np.fft.fft2(rng.standard_normal((N, N))) * np.exp(-2 * (np.pi * .5) ** 2 * ((x * wide) ** 2 + (y * tall) ** 2))).real
    return (a - a.mean()) / a.std()


bend = cloud(90, 60) * 5
rows, cols = np.meshgrid(np.arange(N), np.arange(N), indexing="ij")
wavy = lambda a: a[(rows + np.round(bend).astype(int)) % N, cols]
folds = wavy(cloud(80, 17))                                         # skin pushed together, around the trunk
crease = np.exp(-(wavy(cloud(70, 22)) / .10) ** 2) * np.clip(cloud(50, 40) + .2, 0, 1)
dents, fine = cloud(46, 60), cloud(2.5, 2.5)
scars = np.clip(cloud(9, 14) - 2.1, 0, 1)
high = 1.7 * dents + .30 * folds - .55 * crease + .06 * fine + .8 * scars
bright = .81 + .035 * cloud(70, 90) + .025 * folds - .11 * crease - .10 * scars + .018 * fine + .03 * cloud(8, 24)
slope = lambda axis: np.clip((np.roll(high, 1, axis) - np.roll(high, -1, axis)) * .9, -.8, .8) * .5 + .5
out = np.dstack([np.clip(bright, 0, 1), slope(1), slope(0)])
Image.fromarray((out * 255).round().astype(np.uint8)).save(sys.argv[1], quality=80, method=6)
