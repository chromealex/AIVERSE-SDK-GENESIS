#!/usr/bin/env python3
"""Sunspots of the measured map as distances to their edges, for the Sun's layer of the world viewer.

    python3 tools/solar/spots.py examples/solar/sun/color.jpg examples/world/sun/spots.bin

The map (SDO/HMI, one pixel is 1067 km) is too coarse for a look from near: enlarged, it is a blur. A distance to an edge
enlarges well, so the shader draws the edge itself and breaks it into filaments. The file: "SPT1", width, height, first
row, rows, side of a tile, count (uint32), then for each tile its column and row (uint16) and RGB: 128 + 8 times the
distance in pixels to the edge of the penumbra (inside is above 128), the same for the umbra, activity around the spots.
Pixels outside the tiles are 0, 0, 0. Activity is worked out from the spots, it is not a measured magnetogram.
"""
import struct
import sys

import numpy as np
from PIL import Image
from scipy import ndimage as nd

SIDE, FINE = 32, 3


def edge(field, level):
    """Signed distance in pixels to where a smooth field crosses a level."""
    inside = field > level
    if not inside.any():
        return np.full(field.shape, -99.0)
    return (nd.distance_transform_edt(inside) - nd.distance_transform_edt(~inside)) / FINE


def main(source, out):
    grey = np.asarray(Image.open(source).convert("L"), np.float32)
    height, width = grey.shape
    first, rows = height // 4, height // 2                      # no spots nearer to the poles than 45 degrees
    band = grey[first:first + rows]
    dark = 1 - band / nd.median_filter(band[::4, ::4], 25, mode="nearest").repeat(4, 0).repeat(4, 1)
    dark = nd.gaussian_filter(dark, 0.6, mode=("nearest", "wrap"))
    seeds = dark > 0.13                                         # the JPEG's grain is weaker
    near = nd.maximum_filter(seeds, 41, mode=("nearest", "wrap"))
    active = nd.gaussian_filter(nd.maximum_filter(np.clip(dark * 3, 0, 1), 9, mode=("nearest", "wrap")), 9, mode=("nearest", "wrap"))
    active = np.clip(active * 2.2, 0, 1)
    # The heart of a small spot is smeared by the pixel: there the umbra begins at a part of the spot's own depth.
    deep = nd.maximum_filter(dark, 11, mode=("nearest", "wrap"))
    heart = np.clip(dark / np.clip(deep * 0.62, 0.24, 0.42), 0, 3)
    tiles = []
    for y in range(0, rows, SIDE):
        for x in range(0, width, SIDE):
            if not near[y:y + SIDE, x:x + SIDE].any():
                continue
            m = 24
            yy = np.clip(np.arange(y - m, y + SIDE + m), 0, rows - 1)
            xx = np.arange(x - m, x + SIDE + m) % width
            fine = [nd.zoom(a[np.ix_(yy, xx)], FINE, order=3, grid_mode=True, mode="grid-constant") for a in (dark, heart)]
            cut = slice(m * FINE + FINE // 2, (m + SIDE) * FINE, FINE)
            layers = [np.clip(128 + 8 * nd.gaussian_filter(edge(a, level), FINE * 0.5)[cut, cut], 1, 255) for a, level in zip(fine, (0.10, 1))]
            layers.append(active[y:y + SIDE, x:x + SIDE] * 255)
            tiles.append(struct.pack("<2H", x // SIDE, y // SIDE) + np.stack(layers, -1).round().astype(np.uint8).tobytes())
    with open(out, "wb") as f:
        f.write(b"SPT1" + struct.pack("<6I", width, height, first, rows, SIDE, len(tiles)) + b"".join(tiles))
    print(f"{len(tiles)} tiles, darkest {dark.max():.2f}")


if __name__ == "__main__":
    main(*sys.argv[1:3])
