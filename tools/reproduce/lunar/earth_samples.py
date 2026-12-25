#!/usr/bin/env python3
"""Colours of the small Earth in the sky of the web Moon: EarthSamples.inc, read by WebSun.h.

    python3 tools/reproduce/lunar/earth_samples.py        # numpy, Pillow; a few seconds

One colour a vertex, 128 longitudes from 180 W eastwards on 65 parallels from the north pole. Land and Greenland are
examples/planets/earth-photo.jpg ((c) ESA WorldCover project 2021 / Contains modified Copernicus Sentinel data (2021) processed by
ESA WorldCover consortium, CC BY 4.0). That map has no sea, no Antarctica and no clouds: the sea is one dark blue, ice covers what
lies beyond 80 N and 70 S, and the clouds are drawn, thicker along the equator and in the belts of storms.
"""
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[3]
W, H, FINE = 128, 65, 8
SEA, ICE = np.array([26, 36, 64.]), np.array([246, 249, 252.])


def noise(rng, lat, lon):
    """Smooth noise on the sphere, without a seam: a sum of plane waves through it."""
    p = np.stack([np.cos(lat) * np.cos(lon), np.cos(lat) * np.sin(lon), np.sin(lat)], -1)
    total = np.zeros(lat.shape)
    for size, count in ((9, 32), (19, 40), (37, 48)):
        k = rng.normal(size=(count, 3)); k *= size / np.linalg.norm(k, axis=1, keepdims=True)
        total += np.sin(p @ k.T + rng.uniform(0, 2 * np.pi, count)).sum(-1) / np.sqrt(count) / size ** .5
    return total / total.std()


def main():
    Image.MAX_IMAGE_PIXELS = None
    photo = np.asarray(Image.open(ROOT / "examples/planets/earth-photo.jpg").convert("RGB").resize((W * FINE, (H - 1) * FINE), Image.BOX)).astype(float)
    lat = np.radians(90 - 180 * np.arange(H) / (H - 1)); lon = 2 * np.pi * np.arange(W) / W
    out = np.zeros((H, W, 3))
    for j in range(H):
        rows = photo[max(0, j * FINE - FINE // 2):min(len(photo), j * FINE + FINE // 2)]
        for i in range(W):
            cell = np.take(rows, np.arange(i * FINE - FINE // 2, i * FINE + FINE // 2), axis=1, mode="wrap").reshape(-1, 3)
            land = cell.max(1) > 24; share = land.mean()
            out[j, i] = SEA * (1 - share) + (np.clip(cell[land].mean(0) * 1.35, 0, 255) * share if share else 0)
    grid, along = np.meshgrid(lat, lon, indexing="ij"); degrees = np.degrees(grid)
    rng = np.random.default_rng(7); edge = 3 * noise(rng, grid, along)
    ice = np.clip((degrees - 80 + edge) / 4, 0, 1) + np.clip((-70 - degrees + edge) / 4, 0, 1)
    out += (ICE - out) * np.clip(ice, 0, 1)[..., None]
    belts = .9 * np.exp(-((degrees - 6) / 7) ** 2) + 1.1 * np.exp(-((degrees - 55) / 16) ** 2) + 1.4 * np.exp(-((degrees + 57) / 15) ** 2)
    out += (ICE - out) * (.85 * np.clip((noise(rng, grid, along) + belts - 1.6) / 1.3, 0, 1))[..., None]
    c = np.clip(out + .5, 0, 255).astype(int); words = [f"0x{r:02x}{g:02x}{b:02x}" for r, g, b in c.reshape(-1, 3)]
    text = "// Colours of the Earth's globe, one a vertex. Made by earth_samples.py: ESA WorldCover 2021 / modified Copernicus Sentinel data, CC BY 4.0.\n"
    text += "".join(",".join(words[k:k + 12]) + ",\n" for k in range(0, len(words), 12))
    (Path(__file__).parent / "EarthSamples.inc").write_text(text)
    return c


if __name__ == "__main__":
    main()
