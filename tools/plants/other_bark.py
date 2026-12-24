#!/usr/bin/env python3
"""Barks of the trees of invented planets (tools/plants/otherworld.h) for the forest, all drawn by numbers.

    python3 tools/plants/other_bark.py examples/atlas/plants      # needs numpy and Pillow; then tools/world/etc.py plants

redwood  long strips of soft fibre with deep furrows between them
smooth   a tight skin with rings where leaves once sat, pale spots of lichen
column   twelve ribs of a green stem with cushions of spines along each edge

Brightness in red, x and y of the relief in green and blue, as pack.py writes a bark. The pictures repeat at their edges
and stand for 120 cm around and along the trunk. Close to the eye Closeup.h draws the same three as a relief.
"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image

N, rng = 512, np.random.default_rng(29)
fy, fx = np.meshgrid(np.fft.fftfreq(N), np.fft.fftfreq(N), indexing="ij")
rows, cols = np.meshgrid(np.arange(N), np.arange(N), indexing="ij")


def cloud(wide, tall):
    """Soft noise that repeats, its spots so many pixels wide and tall; mean 0, spread 1."""
    a = np.fft.ifft2(np.fft.fft2(rng.standard_normal((N, N))) * np.exp(-2 * (np.pi * .5) ** 2 * ((fx * wide) ** 2 + (fy * tall) ** 2))).real
    return (a - a.mean()) / a.std()


def save(name, bright, high, steep):
    slope = lambda axis: np.clip((np.roll(high, 1, axis) - np.roll(high, -1, axis)) * steep, -.85, .85) * .5 + .5
    out = np.dstack([np.clip(bright, 0, 1), slope(1), slope(0)])
    Image.fromarray((out * 255).round().astype(np.uint8)).save(Path(sys.argv[1]) / f"bark-{name}.webp", quality=80, method=6)


def redwood():
    bend = np.round(cloud(60, 160) * 7).astype(int)
    lines = lambda wide, tall: cloud(wide, tall)[rows, (cols + bend) % N]
    furrow = np.exp(-(lines(21, 230) / .34) ** 2)                       # where the noise crosses nought: lines that part and meet
    small = np.exp(-(lines(9, 120) / .20) ** 2)
    fibre, thread = lines(3.2, 70), lines(1.5, 26)
    high = -2.6 * furrow - .9 * small + .28 * fibre + .10 * thread + .5 * cloud(40, 120)
    save("redwood", .70 - .36 * furrow - .13 * small + .055 * fibre + .035 * thread + .05 * cloud(50, 90), high, .55)


def smooth():
    bend = np.round(cloud(110, 70) * 6).astype(int)
    level = (rows + bend) % N
    ring = sum(np.exp(-(((level - at + N / 2) % N - N / 2) / 2.6) ** 2) for at in (38, 131, 205, 322, 401, 470))
    sinew = cloud(16, 190)
    spots = np.clip(cloud(20, 22) + .5 * cloud(6, 6) - 1.25, 0, .5) * 2
    dots = np.clip(cloud(3, 3) - 2.1, 0, 1)
    high = 1.5 * cloud(70, 110) + .55 * sinew + .9 * ring + .35 * spots + .9 * dots + .05 * cloud(2, 2)
    save("smooth", .42 + .05 * cloud(80, 90) + .04 * sinew + .22 * spots - .12 * ring - .14 * dots + .02 * cloud(2, 2), high, .55)


def column():
    turn = cols * 12 / N * 2 * np.pi
    rib = .5 + .5 * np.cos(turn)
    edge = np.abs((cols * 12 / N + .5) % 1 - .5)                        # 0 on the edge of a rib
    step = ((rows * 34 / N + .5 * (np.round(cols * 12 / N) % 2)) + .5) % 1 - .5
    cushion = np.exp(-((edge / .10) ** 2 + (step / .26) ** 2))
    fine, dirt = cloud(3, 9), cloud(30, 60)
    high = 6 * rib ** .8 + 1.6 * cushion + .05 * fine
    save("column", .34 + .30 * rib + .42 * cushion + .03 * fine + .04 * dirt, high, .42)


for make in (redwood, smooth, column):
    make()
