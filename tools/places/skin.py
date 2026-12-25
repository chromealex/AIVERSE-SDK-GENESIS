"""Surfaces of the wrecks close up, for examples/world/Wrecks.h: rust, rusticles, flaked paint, eaten planks, silt with what fell on it;
and of the Lost City: young lime, old lime, the serpentinite under them.

    pip install numpy pillow
    python3 tools/places/skin.py [--only NAME ...] [--preview DIR]      # examples/world/wreck/NAME_form.webp, NAME_look.webp, skin.json

Every surface is a height field without a seam, SIDE x SIDE pixels over `metres`, put together from single things: ropes of rust, warts, flakes,
boards. Nothing is a photograph: the shapes follow what the expeditions filmed (docs/places.md). Below a pixel the MACRO grains of the engine go on.
The files are laid out like those of tools/macro/pack.py: mips in one picture, form = slope, height, openness; look = colour, roughness.
"""
import argparse
import json
import math
from pathlib import Path

import numpy as np
from PIL import Image

OUT = Path(__file__).resolve().parents[2] / "examples/world/wreck"
SIDE = 1024
rng = np.random.default_rng(1912)
sm = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
mix = lambda a, b, t: a + (b - a) * t
rgb = lambda *c: np.array(c, np.float32)


def noise(size, seed, aspect=1.):
    """Smooth noise -1..1 without a seam; `size` pixels to a cell, `aspect` times longer downwards."""
    r = np.random.default_rng(seed)
    nx, ny = max(1, round(SIDE / size)), max(1, round(SIDE / size / aspect))
    g = r.uniform(-1, 1, (ny, nx)).astype(np.float32)
    y, x = np.arange(SIDE) * ny / SIDE, np.arange(SIDE) * nx / SIDE
    i, j = y.astype(int), x.astype(int)
    v, u = (y - i)[:, None], (x - j)[None]
    v, u = v * v * (3 - 2 * v), u * u * (3 - 2 * u)
    a, b = i % ny, (i + 1) % ny
    c, d = j % nx, (j + 1) % nx
    return mix(mix(g[np.ix_(a, c)], g[np.ix_(a, d)], u), mix(g[np.ix_(b, c)], g[np.ix_(b, d)], u), v).astype(np.float32)


def fractal(size, seed, octaves=5, aspect=1., rough=.55):
    a = sum(noise(max(size / 2 ** k, 2), seed + 31 * k, aspect) * rough ** k for k in range(octaves))
    return a / a.std() * .5


def blur(a, r):
    f = np.fft.fftfreq(SIDE)[:, None] ** 2 + np.fft.rfftfreq(SIDE)[None] ** 2
    return np.fft.irfft2(np.fft.rfft2(a) * np.exp(-2 * (math.pi * r) ** 2 * f), a.shape).astype(np.float32)


def stamp(h, tag, cy, cx, shape, number):
    """Lays a small height field (NaN outside) on the sheet, the higher wins; `tag` remembers who."""
    n, m = shape.shape
    y, x = (int(cy) + np.arange(n)) % SIDE, (int(cx) + np.arange(m)) % SIDE
    w = np.ix_(y, x)
    over = np.nan_to_num(shape, nan=-1e9) > h[w]
    h[w] = np.where(over, shape, h[w])
    tag[w] = np.where(over, number, tag[w])


def ropes(h, tag, count, long, thick, px, lean, seed):
    """Rusticles hanging against a wall. long, thick: metres (least, most); lean: sideways drift, a field without a seam."""
    r = np.random.default_rng(seed)
    first = tag.max() + 1
    for k in range(count):
        L, R = r.uniform(*long) / px, r.uniform(*thick) ** 1. / px
        n = max(int(L), 8)
        t = np.arange(n) / n
        y0, x0 = r.uniform(0, SIDE, 2)
        # The way down: a slow wander, and every rope keeps to the drift of its neighbours.
        yy = ((y0 + np.arange(n)) % SIDE).astype(int)
        w = np.cumsum(lean[yy, int(x0) % SIDE] * .55) + R * .8 * np.sin(t * L / R / 9 + r.uniform(0, 6)) + R * .4 * np.sin(t * L / R / 3.7 + r.uniform(0, 6))
        beads = 1 + .13 * np.sin(t * L / R * .9 + r.uniform(0, 6)) + .09 * np.sin(t * L / R * 2.1 + r.uniform(0, 6))
        rad = R * beads * (1 - .55 * t) * np.sqrt(np.clip((1 - t) * 9, 0, 1)) * np.clip(t * 12 + .5, 0, 1)
        half = int(R * 1.7) + 2
        c = x0 + w
        x = np.floor(c)[:, None] + np.arange(-half, half + 1)[None]
        d = (x - c[:, None]) / np.maximum(rad, .5)[:, None]
        z = np.sqrt(np.clip(1 - d * d, 0, None)) * rad[:, None] * px + (.25 + .5 * r.random()) * rad[:, None] * px
        z[np.abs(d) >= 1] = -1e9
        xi = (x % SIDE).astype(int)
        yi = np.broadcast_to(yy[:, None], xi.shape)
        over = z > h[yi, xi]
        h[yi[over], xi[over]] = z[over]
        tag[yi[over], xi[over]] = first + k
    return first


def warts(h, tag, count, size, px, seed, flat=.6, long=1.):
    r = np.random.default_rng(seed)
    first = tag.max() + 1
    for k in range(count):
        R = size[0] * (size[1] / size[0]) ** (r.random() ** 2) / px
        n = int(R * 1.6 * max(long, 1)) + 2
        y, x = np.mgrid[-n:n + 1, -n:n + 1].astype(np.float32)
        a, s = r.uniform(0, math.pi), r.uniform(.6, 1) / long
        u, v = x * math.cos(a) + y * math.sin(a), (y * math.cos(a) - x * math.sin(a))
        ang = np.arctan2(v, u)
        d = np.hypot(u * s, v) / R * (1 + .14 * np.sin(3 * ang + r.uniform(0, 6)) + .08 * np.sin(7 * ang + r.uniform(0, 6)))
        cy, cx = r.uniform(0, SIDE, 2)
        base = h[int(cy), int(cx)]
        z = np.where(d < 1, base + flat * R * px * np.sqrt(np.clip(1 - d * d, 0, 1)), np.nan)
        stamp(h, tag, cy - n, cx - n, z, first + k)
    return first


def flakes(h, tag, count, size, px, seed):
    """Fallen pieces of rusticles: short rough logs and shells lying every way."""
    r = np.random.default_rng(seed)
    first = tag.max() + 1
    for k in range(count):
        L, R = r.uniform(*size) / px, 0
        R = L * r.uniform(.16, .42)
        n = int(L * 1.15) + 2
        y, x = np.mgrid[-n:n + 1, -n:n + 1].astype(np.float32)
        a = r.uniform(0, math.tau)
        u, v = x * math.cos(a) + y * math.sin(a), y * math.cos(a) - x * math.sin(a)
        v = v + L * .18 * r.normal() * (u / L) ** 2 * 2
        edge = 1 + .10 * np.sin(u / L * 9 + r.uniform(0, 6)) + .07 * np.sin(u / L * 21 + r.uniform(0, 6))
        d = np.abs(v) / (R * edge)
        end = np.abs(u) + .12 * L * np.sin(v / R * 4 + r.uniform(0, 6))
        z = np.sqrt(np.clip(1 - d * d, 0, 1)) * R * px * r.uniform(.45, .9) + u * px * r.uniform(-.14, .14)
        cy, cx = r.uniform(0, SIDE, 2)
        z = np.where((d < 1) & (end < L), z + h[int(cy), int(cx)] * .8 + .002, np.nan)
        stamp(h, tag, cy - n, cx - n, z, first + k)
    return first


def each(tag, seed):
    """One random number for every thing on the sheet."""
    return np.random.default_rng(seed).random(int(tag.max()) + 2).astype(np.float32)[tag]


def openness(h, px):
    """What is left of the sky between neighbours, from the height over blurred surroundings."""
    o = 0
    for r, w in ((3, .35), (9, .40), (26, .45)):
        o = o + w * np.clip((blur(h, r) - h) / (r * px * .55), 0, 1.4)
    return np.exp(-1.7 * o).astype(np.float32)


PALE, OCHRE, ORANGE, BROWN, DARK, STEEL = rgb(.36, .345, .29), rgb(.30, .19, .10), rgb(.36, .135, .035), rgb(.125, .066, .040), rgb(.030, .020, .016), rgb(.050, .046, .044)


def silted(c, h, px, amount, seed):
    """Silt lies on every little ledge: where the surface looks up the wall, and on what stands out."""
    up = np.clip(-(np.roll(h, -2, 0) - np.roll(h, 2, 0)) / (4 * px) * -1, -1, 1)
    k = sm(.02, .55, up * .8 + .30 * fractal(60, seed) + amount - .4)[..., None]
    return mix(c, PALE * (1 + .22 * fractal(9, seed + 5))[..., None], k * .85)


def curtain():
    metres = 1.8
    px = metres / SIDE
    h, tag = (.004 * fractal(120, 1) + .0015 * fractal(18, 2)).astype(np.float32), np.zeros((SIDE, SIDE), int)
    lean = blur(fractal(300, 3, 4), 18) * .42
    ropes(h, tag, 150, (.30, 1.2), (.009, .024), px, lean, 4)
    ropes(h, tag, 430, (.10, .7), (.004, .013), px, lean * 1.3, 5)
    ropes(h, tag, 26, (.35, 1.1), (.024, .050), px, lean * .7, 6)
    rope = sm(0, 1, (tag > 0).astype(np.float32))
    warts(h, tag, 2300, (.0025, .009), px, 7, .7)
    warts(h, tag, 150, (.010, .034), px, 77, .5, 1.6)
    h = h + .0016 * fractal(14, 8, 4) + .0009 * fractal(5, 9, 2)
    one = each(tag, 10)
    c = mix(BROWN, OCHRE, sm(.35, .95, one)[..., None])
    c = mix(c, ORANGE, (sm(.80, .93, one) * sm(-.3, .5, fractal(120, 11, 4, 3)))[..., None] * .85)
    c = mix(c, DARK, ((1 - rope) * .75)[..., None]) * (1 + .30 * fractal(11, 12, 4))[..., None]
    c = silted(c, h, px, .22 + .10 * fractal(260, 13, 3), 14)
    return metres, h, c, .86 + 0 * h


def crust():
    metres = 1.4
    px = metres / SIDE
    h, tag = (.006 * fractal(150, 21) + .003 * fractal(34, 22)).astype(np.float32), np.zeros((SIDE, SIDE), int)
    warts(h, tag, 900, (.008, .034), px, 23, .42)
    warts(h, tag, 5200, (.003, .011), px, 24, .75)
    pits = sm(.55, 1.1, fractal(46, 25, 4))
    h = h - .009 * pits + .0018 * fractal(12, 26, 4) + .0008 * fractal(5, 27, 2)
    one = each(tag, 28)
    c = mix(BROWN, OCHRE, sm(.3, 1., one * .6 + .4 * sm(-1, 1, fractal(150, 29)))[..., None])
    c = mix(c, ORANGE, (sm(.86, .97, one) * .8)[..., None])
    c = mix(c, DARK, (pits * .85)[..., None]) * (1 + .28 * fractal(9, 30, 4))[..., None]
    return metres, h, silted(c, h, px, .40 + .16 * fractal(200, 31, 3), 32), .9 + 0 * h


def paint():
    metres = 1.4
    px = metres / SIDE
    f = fractal(170, 41, 6)
    skin = sm(-.02, .03, f + .16)                       # 1 where the paint still holds
    lift = np.clip(blur(skin, 5) - .5, 0, .5) * skin
    h = (.0016 * skin + .004 * (sm(.0, .25, .30 - np.abs(f + .02)) * skin) - .001 * lift + .0022 * fractal(24, 42, 5) * (1 - .8 * skin)).astype(np.float32)
    tag = np.zeros((SIDE, SIDE), int)
    warts(h, tag, 500, (.004, .016), px, 43, .5)
    blister = (tag > 0)
    h = h + .0006 * fractal(6, 44, 3)
    rust = mix(BROWN, OCHRE, sm(-.4, .8, fractal(60, 45, 5))[..., None]) * (1 + .3 * fractal(9, 46, 4))[..., None]
    c = mix(rust, rgb(.5, .5, .5) * (1 + .12 * fractal(50, 47, 5, 4))[..., None], (skin * (1 - .8 * blister))[..., None])     # grey: takes the colour of the ship's paint
    return metres, h, c, mix(.92, .62, skin), skin * (1 - .8 * blister)


def planks():
    metres = 1.56
    px = metres / SIDE
    y, x = np.mgrid[0:SIDE, 0:SIDE].astype(np.float32)
    wide = SIDE / 12
    row, across = np.floor(x / wide).astype(int), (x % wide) / wide
    own = np.random.default_rng(51).random((12, 6))
    grain = fractal(5, 52, 3, 26) * .6 + fractal(12, 53, 4, 14) * .6
    seam = sm(.055, .02, np.minimum(across, 1 - across))
    joint = np.abs(((y / SIDE + own[row, 0]) % 1) - .5) * SIDE
    seam = np.maximum(seam, sm(4, 1.5, joint))
    # Borers left the harder grain standing and ate through in places, down to the steel of the deck.
    eaten = sm(.42, .85, fractal(60, 54, 5, 2.2) + .35 * (own[row, 1] - .5) + .22 * grain)
    cup = (across - .5) ** 2 * .010
    h = (.012 + cup + .0045 * grain * (1 - eaten) + .004 * (own[row, 2] - .5) - .010 * seam * (1 - eaten) - .034 * eaten + .003 * fractal(20, 55, 4) * eaten).astype(np.float32)
    wood = mix(rgb(.115, .092, .066), rgb(.235, .20, .150), np.clip(.5 + .45 * grain + .5 * (own[row, 3] - .5), 0, 1)[..., None])
    c = mix(wood, rgb(.02, .018, .016), (seam * .85)[..., None])
    c = mix(c, mix(BROWN, OCHRE, sm(-.6, .9, fractal(40, 56, 5))[..., None]) * .8, eaten[..., None])
    k = sm(.0, .8, fractal(200, 57, 4) + .5 * eaten - .15)[..., None]
    return metres, h, mix(c, PALE * .95, k * .12), .9 + 0 * h      # a strong bloom would repeat every metre and a half over a whole deck


def litter():
    metres = 1.8
    px = metres / SIDE
    h, tag = (.012 * fractal(260, 61, 4) + .0022 * fractal(40, 62, 4)).astype(np.float32), np.zeros((SIDE, SIDE), int)
    much = blur(fractal(330, 63, 3), 20)
    flakes(h, tag, 420, (.018, .060), px, 64)
    flakes(h, tag, 900, (.006, .024), px, 65)
    h = np.where(much < -.25, mix(h, .012 * fractal(260, 61, 4), .75), h) + .0012 * fractal(9, 66, 4)
    lies = (tag > 0) & (much >= -.25)
    one = each(tag, 67)
    c = mix(OCHRE, BROWN, one[..., None])
    c = mix(c, ORANGE, sm(.80, .95, one)[..., None] * .7)
    c = mix(PALE * rgb(1.02, 1., .95), c, (lies * .75)[..., None])
    k = sm(-.2, .9, fractal(45, 68, 5) + .4)[..., None]
    return metres, h.astype(np.float32), mix(c, PALE, k * .72) * (1 + .16 * fractal(6, 69, 3))[..., None], .93 + 0 * h


def frost():
    """Lime that is still growing: snow-white fingers grown together, all pointing up."""
    metres = 1.0
    px = metres / SIDE
    f = 1 - np.abs(fractal(70, 71, 4, 2.4) + .35 * fractal(120, 72, 3)) * 1.5
    g = 1 - np.abs(fractal(21, 73, 3, 1.9)) * 1.4
    h, tag = (.009 * f + .0022 * g + .009 * fractal(170, 74, 3)).astype(np.float32), np.zeros((SIDE, SIDE), int)
    ropes(h, tag, 190, (.02, .10), (.003, .011), px, 0 * h + .05 * fractal(200, 75, 3), 76)
    h = h[::-1].copy()                                                 # what hung now stands
    tag = tag[::-1].copy()
    warts(h, tag, 420, (.010, .045), px, 82, .55, 1.3)
    warts(h, tag, 3200, (.002, .010), px, 77, .8)
    pits = sm(.6, 1.2, fractal(20, 78, 4))
    h = h - .006 * pits + .0010 * fractal(7, 79, 3)
    deep = np.clip((blur(h, 14) - h) / .006, 0, 1)
    c = mix(rgb(.84, .83, .79), rgb(.60, .55, .43), (deep * .8)[..., None])
    c = mix(c, rgb(.62, .47, .22), (sm(.9, 1.7, fractal(120, 80, 4)) * .45)[..., None])
    return metres, h, c * (1 + .06 * fractal(9, 81, 3))[..., None], .8 + 0 * h


def lime():
    """Old calcite: knobs and pits like badly poured cement, stained in the hollows, dust on what looks up."""
    metres = 1.7
    px = metres / SIDE
    h, tag = (.016 * fractal(190, 91, 4) + .006 * fractal(40, 92)).astype(np.float32), np.zeros((SIDE, SIDE), int)
    warts(h, tag, 260, (.022, .085), px, 93, .55, 1.25)
    warts(h, tag, 1500, (.006, .026), px, 94, .7)
    warts(h, tag, 4200, (.0025, .008), px, 95, .8)
    pits = sm(.45, 1.1, fractal(30, 96, 5))
    holes = sm(.95, 1.5, fractal(13, 97, 3))
    h = h - .015 * pits - .006 * holes + .0022 * fractal(10, 98, 4)
    deep = np.clip((blur(h, 20) - h) / .014, 0, 1)
    one = each(tag, 99)
    c = mix(rgb(.52, .48, .385), rgb(.36, .305, .205), one[..., None] * .7)
    c = mix(c, rgb(.115, .080, .042), (np.maximum(deep, .8 * pits) * .80)[..., None])
    c = mix(c, rgb(.40, .24, .070), (sm(.7, 1.6, fractal(75, 100, 5)) * .55)[..., None])
    c = c * (1 + .20 * fractal(8, 101, 4))[..., None]
    up = np.clip((np.roll(h, -2, 0) - np.roll(h, 2, 0)) / (4 * px), -1, 1)
    return metres, h, mix(c, rgb(.56, .52, .42), sm(.25, .9, up)[..., None] * .5), .9 + 0 * h


def serpent():
    """Serpentinite of the mantle: dark, broken along smooth faces, white veins, small worms' tubes of lime."""
    metres = 2.2
    px = metres / SIDE
    r = np.random.default_rng(111)
    h = np.full((SIDE, SIDE), -1e9, np.float32)                        # tilted faces: the highest of many planes, cut along cracks
    who = np.zeros((SIDE, SIDE), int)
    y, x = np.mgrid[0:SIDE, 0:SIDE].astype(np.float32)
    x, y = x + 34 * fractal(120, 112), y + 34 * fractal(120, 113)
    near = np.full((2, SIDE, SIDE), 1e9, np.float32)
    for k in range(90):
        cx, cy, a, long = r.uniform(0, SIDE), r.uniform(0, SIDE), r.uniform(-.5, .5), r.uniform(1.4, 2.6)
        dx, dy = (x - cx + SIDE / 2) % SIDE - SIDE / 2, (y - cy + SIDE / 2) % SIDE - SIDE / 2
        u, v = dx * math.cos(a) + dy * math.sin(a), dy * math.cos(a) - dx * math.sin(a)
        d = np.hypot(u / long, v)
        first = d < near[0]
        near[1] = np.where(first, near[0], np.minimum(near[1], d))
        near[0] = np.where(first, d, near[0])
        h = np.where(first, (u * r.uniform(-.16, .16) + v * r.uniform(-.24, .24)) * px + r.uniform(0, .034), h)
        who = np.where(first, k, who)
    crack = sm(7, .5, near[1] - near[0]) * sm(-.7, .9, fractal(90, 122, 3))
    h = blur(h, 1.5) - .010 * crack + .007 * fractal(60, 114, 5) + .0014 * fractal(9, 115, 3)
    one = np.random.default_rng(116).random(91).astype(np.float32)[who]
    c = mix(rgb(.050, .058, .049), rgb(.082, .084, .066), one[..., None])
    c = mix(c, rgb(.17, .105, .045), (sm(.2, 1.5, fractal(130, 117, 5)) * .7)[..., None])
    vein = sm(.045, .012, np.abs(fractal(210, 118, 5, .5) + .1)) * sm(-.2, .5, fractal(260, 119, 3))
    c = mix(c, rgb(.55, .54, .47), (vein * .85)[..., None]) * (1 + .30 * fractal(7, 120, 4))[..., None]
    tag = np.zeros((SIDE, SIDE), int)
    ropes(h, tag, 520, (.008, .035), (.0011, .0021), px, 0 * h, 121)
    c = np.where((tag > 0)[..., None], rgb(.66, .64, .57), c)
    return metres, h.astype(np.float32), c, .75 + 0 * h


# What goes on below a pixel: profiles of the engine's MACRO as the ground has them (examples/world/materials/layers.json).
GRAINS = dict(curtain="duricrust", crust="duricrust", paint="lichen", planks="driftwood", litter="clay", frost="snow", lime="duricrust", serpent="rock")
SURFACES = dict(curtain=curtain, crust=crust, paint=paint, planks=planks, litter=litter, frost=frost, lime=lime, serpent=serpent)


def halve(a):
    return (a[::2, ::2] + a[1::2, ::2] + a[::2, 1::2] + a[1::2, 1::2]) / 4


def column(first):
    """All mips in one picture, SIDE x 2 SIDE: the one of size s at the row 2 SIDE - 2 s."""
    out, a = np.zeros((2 * SIDE, SIDE, first.shape[2]), np.float32), first
    while True:
        s = a.shape[0]
        out[2 * SIDE - 2 * s:2 * SIDE - s, :s] = a
        if s == 1:
            return out
        a = halve(a)


def main():
    q = argparse.ArgumentParser()
    q.add_argument("--only", nargs="*", default=list(SURFACES))
    q.add_argument("--preview")
    a = q.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    ground = json.loads((OUT.parent / "materials/layers.json").read_text())["layers"]
    table = json.loads((OUT / "skin.json").read_text()) if (OUT / "skin.json").exists() else {}
    for name in a.only:
        metres, h, c, rough, *mask = SURFACES[name]()
        px = metres / SIDE
        c = np.clip(c, .002, .98)
        slope = np.stack([(np.roll(h, -1, 1) - np.roll(h, 1, 1)) / (2 * px), (np.roll(h, -1, 0) - np.roll(h, 1, 0)) / (2 * px)], -1)
        slope = slope / np.maximum(1, np.hypot(*np.moveaxis(slope, 2, 0)) / 2.6)[..., None]
        steep, low, deep = 2.6, float(np.percentile(h, .2)), float(np.percentile(h, 99.8) - np.percentile(h, .2))
        sky = openness(h, px)
        look = column(np.dstack([c, (mask[0] if mask else rough)]))
        form = column(np.dstack([slope, np.clip((h - low) / deep, 0, 1), sky]))
        form[..., :2] = form[..., :2] / steep * .5 + .5
        look[..., :3] = np.sqrt(np.clip(look[..., :3], 0, 1))
        for kind, p in (("form", form), ("look", look)):
            Image.fromarray(np.clip(np.round(p * 255), 0, 255).astype(np.uint8), "RGBA").save(OUT / f"{name}_{kind}.webp", quality=84 if kind == "form" else 88, alpha_quality=80, method=5, exact=True)
        table[name] = dict(metres=metres, deep=round(deep, 5), steep=steep, mean=[round(float(v), 4) for v in c.reshape(-1, 3).mean(0)], order=list(SURFACES).index(name), macro=GRAINS[name], packed=ground[GRAINS[name]]["packed"], grit=ground[GRAINS[name]]["grit"])
        print(name, table[name]["mean"], [(OUT / f"{name}_{k}.webp").stat().st_size // 1000 for k in ("form", "look")], "KB")
        if a.preview:
            n = np.dstack([-slope, np.ones((SIDE, SIDE))])
            n /= np.linalg.norm(n, axis=2, keepdims=True)
            s = np.array([-.45, -.55, .70])
            lit = np.clip(n @ (s / np.linalg.norm(s)), 0, 1) * .85 * np.clip(sky * 1.3, 0, 1) + .25 * sky
            p = c * lit[..., None] * 2.4
            Image.fromarray((np.clip(p / (1 + .25 * p), 0, 1) ** (1 / 2.2) * 255).astype(np.uint8)).save(Path(a.preview) / f"{name}.jpg", quality=90)
    (OUT / "skin.json").write_text(json.dumps(table) + "\n")


if __name__ == "__main__":
    main()
