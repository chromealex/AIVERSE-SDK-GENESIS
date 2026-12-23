"""The fence of the Earthquake Trail at Point Reyes: put up again where the fault cut one in April 1906 and drew its halves some five metres apart (16 feet by the park, 18
by the USGS). Blue posts mark the line of the break. The build of the fence, its height and the number of posts are drawn by eye. North of the model runs along the fault."""
import math

import numpy as np

from kit import srgb
from ruin import board

GREY, POST, BLUE = srgb('#857d70'), srgb('#6f675b'), srgb('#2f5f93')


def run(B, x0, x1, y, seed):
    r = np.random.default_rng(seed); step = 2.4; n = max(1, round(abs(x1 - x0) / step)); X = np.linspace(x0, x1, n + 1)
    for i, x in enumerate(X):
        h = 1.32 + r.normal(0, .03); B.beam((x, y, 0), (x + r.normal(0, .02), y + r.normal(0, .02), h), .13, .13, 'wood', np.array(POST) * r.uniform(.85, 1.15), up=(0, 1, 0)); B.quad((x - .065, y - .065, h), (x + .065, y - .065, h), (x + .065, y + .065, h), (x - .065, y + .065, h), 'wood', POST)
    for a, b in zip(X, X[1:]):
        for z in (.32, .62, .92, 1.2):
            board(B, (a - .06, y + .085, z + r.normal(0, .015)), (b + .06, y + .085, z + r.normal(0, .015)), .14, .025, int(r.integers(1 << 30)), GREY)


def build(B):
    run(B, -22, -.5, 2.5, 1); run(B, .5, 22, -2.5, 2)
    for k, y in enumerate(np.arange(-60, 61, 10)):
        x = .25 * math.sin(k * 1.7); B.prism([(x - .07, y - .07), (x + .07, y - .07), (x + .07, y + .07), (x - .07, y + .07)], 0, 1.05, 'paint', BLUE)
