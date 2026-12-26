"""The mat of flattened grass under a meadow: every blade of it by itself, and its pictures for the materials turf and straw.

    pip install numpy pillow
    python3 tools/macro/sward.py          # examples/atlas/ground/straw_{shape,tone}.webp, straw_deep.bin, its rows in ground.json, and sward.json
    python3 tools/macro/pack.py layers examples/world/materials --only turf,straw

The pictures are what one sees from a metre and farther. Nearer than that the shader of the ground lays the same blades out of
sward.json (examples/world/Sward.h): same places, sharp edges, nothing changes its place on the way down. So whatever is drawn
here is drawn there by the same formulas; who changes one changes the other.

sward.json: side and high (metres), blades: 24 hexadecimal digits each, twelve bytes, big endian where two belong together
  0-1 x, 2-3 y of the middle, in 1/65536 of the side, y down the picture; 4-5 turn, in 1/65536 of a circle, from x towards y
  6 half the length, v / 255 * LONG; 7 half the width, v / 255 * WIDE; 8 height of the middle, v / 255 * high
  9 rise from the middle to the tip, (v / 255 - .5) * high; 10 bend: it leaves its line by (v / 255 - .5) * l * l times half the length
  11 high four bits: place in the palette, 0 to 1, low four: brightness, .5 to 1.4
Sizes: blades of meadow grasses are two to five millimetres wide (Poa pratensis 2-4, Festuca rubra up to 2, Dactylis glomerata 4-8), their roots
.1 to .3 mm (Jackson, Mooney & Schulze 1997: fine roots of grassland .22 mm on average).
"""
import json
import math
import zlib
from pathlib import Path

import numpy as np
from PIL import Image

GROUND = Path(__file__).resolve().parents[2] / "examples" / "atlas" / "ground"
SIDE, HIGH, LONG, WIDE = .32, .0045, .13, .004
SIZE, FINER = 1024, 2


def lay(rng):
    """Long ones on top and few, short ones below and many; fine roots on the soil itself."""
    rows = []

    def strew(count, long, wide, high, place, bright, tilt=.3, bend=.35):
        for _ in range(count):
            z = rng.uniform(*high); rise = np.clip(rng.normal(0, tilt) * .5, -.45, .45)
            rise = max(min(rise, (HIGH - z) / HIGH), -(z - .0002) / HIGH) if z > .0002 else 0
            half = rng.uniform(*long) / 2
            rows.append((rng.random(), rng.random(), rng.random(), half / LONG, half * 2 * rng.uniform(*wide) / 2 / WIDE if wide[0] < 1 else rng.uniform(*wide) * 1e-3 / 2 / WIDE, z / HIGH, rise + .5, rng.uniform(-bend, bend) + .5, rng.uniform(*place), (rng.uniform(*bright) - .5) / .9))
    strew(90, (.03, .09), (.18, .36), (0, .0002), (0, .22), (1.1, 1.4), 0, .5)          # roots and threads
    strew(330, (.05, .13), (2., 3.6), (.0003, .0018), (.30, .62), (.55, .85))
    strew(270, (.07, .17), (2.4, 4.4), (.0013, .0031), (.42, .80), (.75, 1.10))
    strew(80, (.10, .24), (2.6, 5.2), (.0026, .0042), (.55, 1.), (.95, 1.35))
    return np.array(rows)


def packed(rows):
    out = []
    for x, y, turn, long, wide, z, rise, bend, place, bright in rows:
        two = [int(v * 65536) & 65535 for v in (x, y, turn)]; one = [int(np.clip(v, 0, 1) * 255 + .5) for v in (long, wide, z, rise, bend)]
        out.append(b"".join(v.to_bytes(2, "big") for v in two) + bytes(one) + bytes([int(np.clip(place, 0, 1) * 15 + .5) << 4 | int(np.clip(bright, 0, 1) * 15 + .5)]))
    return out


def unpacked(b):
    return ([int.from_bytes(b[i:i + 2], "big") / 65536 for i in (0, 2, 4)], b[6] / 255 * LONG, b[7] / 255 * WIDE, b[8] / 255 * HIGH, (b[9] / 255 - .5) * HIGH, b[10] / 255 - .5, (b[11] >> 4) / 15, .5 + .9 * (b[11] & 15) / 15)


def smooth(a, b, v):
    v = np.clip((v - a) / (b - a), 0, 1); return v * v * (3 - 2 * v)


def noise(n, seed, count):
    """Waves of `count` lattices, without a seam, 0..1."""
    rng = np.random.default_rng(seed); out = np.zeros((n, n)); all_ = 0.; f = 12
    for o in range(count):
        g = rng.random((f, f)); at = np.arange(n) / n * f; i = at.astype(int); t = at - i; t = t * t * (3 - 2 * t); j = (i + 1) % f; i %= f
        a = g[np.ix_(i, i)] * (1 - t) + g[np.ix_(i, j)] * t; b = g[np.ix_(j, i)] * (1 - t) + g[np.ix_(j, j)] * t; out += (a * (1 - t[:, None]) + b * t[:, None]) * .7 ** o; all_ += .7 ** o; f *= 2
    return out / all_


def draw(blades, n):
    step = SIDE / n; soil = noise(n, 5, 6); height = -.0006 * (1 - soil); tone = .62 + .76 * soil; place = .18 * soil; slope = np.stack([(np.roll(height, -1, a) - np.roll(height, 1, a)) / (2 * step) for a in (1, 0)], -1)
    for b in blades:
        (x, y, turn), half, wide, z, rise, bend, q, bright = unpacked(b); a = turn * 2 * math.pi; c, s = math.cos(a), math.sin(a); r = half + wide
        cx, cy = x * SIDE, y * SIDE; i = np.arange(math.floor((cx - r) / step), math.ceil((cx + r) / step) + 1); j = np.arange(math.floor((cy - r) / step), math.ceil((cy + r) / step) + 1)
        u, v = np.meshgrid((i + .5) * step - cx, (j + .5) * step - cy); l = (u * c + v * s) / half; across = -u * s + v * c - bend * l * l * half
        edge = wide * np.minimum(1, (1 - l) * 2.4 + .06); k = across / np.maximum(edge, 1e-6); h = z + rise * l; at = np.ix_(j % n, i % n); on = (np.abs(l) < 1) & (np.abs(k) < 1) & (h > height[at])
        sway = np.arctan(2 * bend * l); X = np.stack([c * np.cos(sway) - s * np.sin(sway), s * np.cos(sway) + c * np.sin(sway)], -1); Y = np.stack([-X[..., 1], X[..., 0]], -1); hollow = .34 * k - .9 * np.sign(k) * smooth(.80, 1., np.abs(k))      # a folded leaf, its rims turned down
        g = X * (rise / half) + Y * hollow[..., None]
        for whole, new in ((height, h), (tone, np.full_like(h, bright)), (place, np.clip(q + .10 * l, 0, 1)), (slope, g)):
            w = whole[at]; w[on] = new[on]; whole[at] = w
    return height, slope, tone * (.52 + .48 * np.clip(height / HIGH, 0, 1)), place      # what the shadows of the others leave of the light


def main():
    blades = packed(lay(np.random.default_rng(1851))); order = sorted(blades, key=lambda b: b[8])
    (GROUND / "sward.json").write_text(json.dumps({"side": SIDE, "high": HIGH, "long": LONG, "wide": WIDE, "blades": "".join(b.hex() for b in order)}, separators=(",", ":")) + "\n")
    height, slope, tone, place = draw(order, SIZE * FINER); covered = float((height > 0).mean())
    sky = .42 + .58 * smooth(-.0004, HIGH * .75, height); less = lambda a: a.reshape(SIZE, FINER, SIZE, FINER, *a.shape[2:]).mean((1, 3)); height, slope, tone, place, sky = map(less, (height, slope, tone, place, sky))
    lo, hi = float(height.min()), float(height.max()); n = np.concatenate([slope[..., :1], -slope[..., 1:]], -1) / np.sqrt(1 + (slope ** 2).sum(-1, keepdims=True))      # the pictures lie with their y up
    save = lambda name, a: Image.fromarray((np.clip(np.stack(a, -1), 0, 1) * 255 + .5).astype(np.uint8)).save(GROUND / f"straw_{name}.webp", quality=92, method=6)
    save("shape", (n[..., 0] * .5 + .5, n[..., 1] * .5 + .5, (height - lo) / (hi - lo))); save("tone", (tone / 2, place, sky))
    deep = ((height - lo) / (hi - lo)).reshape(SIZE // 2, 2, SIZE // 2, 2).mean((1, 3)); d = np.round(deep * 4095).astype(np.int32); d = np.diff(d, axis=1, prepend=0) & 65535; (GROUND / "straw_deep.bin").write_bytes(zlib.compress((d & 255).astype(np.uint8).tobytes() + (d >> 8).astype(np.uint8).tobytes(), 9))
    path = GROUND / "ground.json"; table = json.loads(path.read_text()); table["straw"] = {"side": SIDE, "deep": round(hi - lo, 6), "middle": round((float(height.mean()) - lo) / (hi - lo), 4), "stone": round(float(place.mean()), 4), "sky": round(float(sky.mean()), 4)}
    path.write_text(json.dumps(table, separators=(",", ":")) + "\n"); print(len(order), "blades,", round(covered * 100), "% covered", table["straw"])


if __name__ == "__main__":
    main()
