#!/usr/bin/env python3
"""Maps and rings of Uranus and Neptune for the AIVERSE viewer, in the colours an eye would see.

    python3 tools/solar/ice.py ALBEDO [--out examples/solar] [uranus] [neptune]

ALBEDO is `1995low.tab` of Karkoschka's full-disc spectra (PDS Atmospheres, gbat_0001, doi:10.17189/2bp8-k793). The colour
of the disc is computed from it: CIE 1931 observer, sunlight, white held at D65. Filters of Hubble and Voyager do not see the
methane bands between them, so their pictures come out too grey (Uranus) or, stretched, too blue (Neptune).

What changes with latitude and where the clouds are comes from the literature (docs/ice-giants.md); the threads of a cloud are
drawn. Neptune stands as Voyager 2 saw it in August 1989, Uranus as Hubble saw it in 2022-2024.

Writes <id>/color.jpg, equirectangular, 180 W at the left edge: a methane cloud of high cover is mixed in as CLOUD, from which the
viewer reads the cover back; and <id>/rings.png: a row for every direction, 0 at the -x axis of the planet as in the map,
radii between the edges in `view.rings` of bodies.json; colour, and in alpha the share of light that passes straight down.
"""
import argparse, pathlib
import numpy as np
from PIL import Image

W, H = 4096, 2048
CLOUD = .85                                                  # linear, all three channels
NEPTUNE_BOOST = 10                                           # of the rings' optical depth; the caption says so


def spectrum(path, body):
    t = np.loadtxt(path); l, a = t[:, 0], t[:, {"uranus": 5, "neptune": 6}[body]]
    g = lambda m, lo, hi: np.exp(-.5 * ((l - m) / np.where(l < m, lo, hi)) ** 2)           # Wyman, Sloan, Shirley 2013
    xyz = np.stack([1.056 * g(599.8, 37.9, 31) + .362 * g(442, 16, 26.7) - .065 * g(501.1, 20.4, 26.2), .821 * g(568.8, 46.9, 40.5) + .286 * g(530.9, 16.3, 31.1), 1.217 * g(437, 11.8, 36) + .681 * g(459, 26, 13.8)], 1)
    sun = 1 / (l ** 5 * (np.exp(1.4388e7 / (l * 5772)) - 1)); w = xyz * sun[:, None]
    c = (w * a[:, None]).sum(0) / w.sum(0) * [.95047, 1, 1.08883]
    return np.array([[3.2406, -1.5372, -.4986], [-.9689, 1.8758, .0415], [.0557, -.2040, 1.0570]]) @ c


def step(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)


def waves(rng, x, n, lo, hi):
    """A smooth line through 0 of n waves, lo..hi per degree."""
    return sum(rng.normal() * np.sin(2 * np.pi * rng.uniform(lo, hi) * x + rng.uniform(0, 7)) for _ in range(n)) / n ** .5


def cloud(cover, rng, lat, lon, long, high, threads, share, tilt=0, bend=0, wide=(.10, .34)):
    """Threads of ice in a box `long` by `high` degrees; tilt: degrees up per degree east; bend: the ends lie so much higher than the middle."""
    k = W / 360; c = np.cos(np.radians(lat)); half = long / 2 + 2; x = np.arange(int((lon - half + 180) * k), int((lon + half + 180) * k)); at = (x + .5) / k - 180 - lon
    top = int((90 - lat - high - abs(tilt) * half - abs(bend) - 2) * H / 180); low = int((90 - lat + high + abs(tilt) * half + abs(bend) + 2) * H / 180); top, low = max(top, 0), min(low, H); y = 90 - (np.arange(top, low) + .5) * 180 / H - lat
    box = np.zeros((low - top, len(x)))
    for i in range(threads + 2):                             # the first two are the veil the threads hang in
        veil = i < 2; mid = rng.normal() * long * (.08 if veil else .22); l = long * (rng.uniform(.7, 1) if veil else rng.uniform(.16, .55)); off = rng.normal() * high * (.1 if veil else .30); w = high * rng.uniform(.22, .4) if veil else rng.uniform(*wide)
        u = (at - mid) / (l / 2); line = off + tilt * at + bend * (2 * at / long) ** 2 + waves(rng, at * c, 4, .05, .35) * high * .05
        on = np.clip(1 - u * u, 0, 1) ** .8 * np.clip(.62 + .55 * waves(rng, at * c, 6, .05, .42), .10, 1.15); body = np.exp(-np.abs((y[:, None] - line) / w) ** 1.6)
        box = 1 - (1 - box) * (1 - np.clip(body * on * share * (.30 if veil else rng.uniform(.5, 1)), 0, .97))
    ix = x % W; cover[top:low, ix] = 1 - (1 - cover[top:low, ix]) * (1 - box)


def lanes(rng, lat, n, size):
    """Faint bands, a few degrees wide each."""
    return size * sum(rng.normal() * np.exp(-((lat - rng.uniform(-88, 88)) / rng.uniform(1.2, 5)) ** 2) for _ in range(n))


def uranus(disc, lat, rng):
    """Bright hood of the summer pole from about 45 N: haze that sends back green and red, over air with half the methane of the equator (Irwin et
    al. 2024, James et al. 2023). The south has lost its own; since 2007 it goes into the night."""
    belt, pole = disc * [.90, .955, .985], disc * [1.30, 1.11, 1.045]
    hood = step(34, 54, lat) * (1 - .10 * step(62, 86, lat)); c = belt + (pole - belt) * hood[:, None]
    c *= 1 + (.028 * np.exp(-((lat - 47) / 3.2) ** 2) - .020 * np.exp(-((lat - 33) / 6) ** 2) + .018 * np.exp(-(lat / 7) ** 2) - .03 * step(-20, -60, lat) + lanes(rng, lat, 26, .006))[:, None] * np.array([1.3, 1, .8])
    cover = np.zeros((H, W))
    for la, lo, lg, hi, n, s in ((32, -20, 7, 1.3, 7, .55), (34, 96, 4, .8, 5, .40), (28, 150, 5, 1, 5, .35), (39, -118, 3, .7, 4, .35), (-34, 25, 6, 1.4, 6, .30)): cloud(cover, rng, la, lo, lg, hi, n, s)
    return c, cover


def neptune(disc, lat, rng):
    """Bands and clouds of August 1989: Smith et al. 1989, Science 246, 1422. The Great Dark Spot itself is a hurricane of the viewer."""
    dark = lambda a, b, s: step(a - s, a + s, lat) * (1 - step(b - s, b + s, lat))
    k = 1 + lanes(rng, lat, 34, .014) + .045 * np.exp(-((lat + 20) / 13) ** 2) - .055 * dark(6, 25, 6) - .125 * dark(-69, -45, 6) - .05 * step(-68, -80, lat) - .02 * step(35, 60, lat) + .022 * np.exp(-((lat + 42) / 2.5) ** 2)
    c = disc * np.power(k[:, None], [1.7, 1.15, .75]); cover = np.zeros((H, W)); add = lambda *a, **q: cloud(cover, rng, *a, **q)
    add(-31.0, -57, 27, 3.2, 26, .85, bend=2.6)             # the bright companion under the Great Dark Spot
    add(-30.0, -66, 13, 1.8, 14, .95, bend=.8)
    add(-27.5, -35, 14, 1.8, 11, .60, tilt=-.10); add(-29, -14, 22, 1.6, 9, .42, tilt=-.16)      # the trail that leaves it eastwards
    add(-14.8, -68, 15, 1.0, 5, .35, bend=-1.2)
    add(-42, -128, 8, 2.6, 17, .90, wide=(.12, .4)); add(-41, -121, 4, 1, 6, .5)                  # the Scooter
    add(-54, -30, 5.5, 1.9, 13, .85)                        # over the core of the second dark spot
    for i in range(9): add(-71 + rng.normal() * .7, -165 + i * 10.5 + rng.normal() * 2, 13, 1.2, 4, .42 + .2 * rng.random())        # the south polar feature, an arc of 90 degrees
    for i in range(15): add(27.5 + rng.normal() * 1.5, -180 + i * 24 + rng.normal() * 6, rng.uniform(14, 34), 1.4, int(rng.integers(3, 8)), rng.uniform(.30, .75), tilt=rng.normal() * .015)      # streamers of 27 N, they throw shadows
    for i in range(9): add(-22 + rng.normal() * 9, 5 + i * 26 + rng.normal() * 8, rng.uniform(8, 24), 1.1, 4, rng.uniform(.15, .38), tilt=rng.normal() * .03)
    for i in range(6): add(rng.uniform(-50, -36), i * 60 + rng.normal() * 12, rng.uniform(10, 26), .8, 3, rng.uniform(.12, .30))
    return c, cover


# name, half axis, km; width at the near and the far end of the orbit; optical depth there; eccentricity; where the near end lies. French et al. 1991; Karkoschka 2001
URANUS = (("6", 41837, 1.6, 2.2, .25, .18, .0010, 20), ("5", 42234, 1.9, 4.9, .48, .18, .0019, 140), ("4", 42570, 2.4, 4.4, .30, .16, .0011, 250), ("alpha", 44718, 4.8, 10, .7, .3, .0008, 80), ("beta", 45661, 6.1, 11.4, .35, .20, .0004, 200),
          ("eta", 47175, 1.9, 2.7, .25, .16, 0, 0), ("eta c", 47196, 40, 40, .02, .02, 0, 0), ("gamma", 47627, 3.6, 4.7, .9, .7, .0011, 310), ("delta c", 48293, 11, 11, .03, .03, 0, 0), ("delta", 48300, 4.1, 6.1, .6, .3, 0, 0), ("lambda", 50023, 2, 2, .1, .1, 0, 0), ("epsilon", 51149, 19.7, 96.4, 2.5, .5, .0079, 170))
NEPTUNE = (("Galle", 42000, 2000, 1e-4), ("Le Verrier", 53200, 113, .0062), ("Lassell", 55200, 4000, 1e-4), ("Arago", 57200, 100, .003), ("Adams", 62932, 32, .011))
ARCS = ((247, 257, .09), (261, 264, .07), (265, 266, .07), (276, 280, .06), (284.5, 285.5, .04))        # Porco 1991, Voyager 2: Fraternite, Egalite 2 and 1, Liberte, Courage


def rings(key, lo, hi, n=4096):
    m = 512 if key == "neptune" else 256; step_ = (hi - lo) / n; km = lo + (np.arange(n) + .5) * step_; f = (np.arange(m) + .5) / m * 360; tau = np.zeros((m, n))
    part = lambda r, w: np.clip((np.minimum(km + step_ / 2, r + w / 2) - np.maximum(km - step_ / 2, r - w / 2)) / step_, 0, 1)
    if key == "uranus":
        for name, a, w0, w1, t0, t1, e, at in URANUS:
            for i, x in enumerate(np.radians(f - at)): s = .5 - .5 * np.cos(x); tau[i] = np.maximum(tau[i], part(a * (1 - e * np.cos(x)), w0 + (w1 - w0) * s) * np.exp(np.log(t0) + np.log(t1 / t0) * s))
        colour = (.325, .315, .305)
    else:
        for name, a, w, t in NEPTUNE: tau = np.maximum(tau, part(a, w) * t * NEPTUNE_BOOST)
        for a, b, t in ARCS:
            on = step(a - .6, a + .4, f) * (1 - step(b - .4, b + .6, f)) * (.8 + .2 * np.cos(np.radians(f * 41))); tau = np.maximum(tau, on[:, None] * part(62932, 15 * 2) * t * NEPTUNE_BOOST)
        tau = np.where(tau > 0, np.maximum(tau, 1 / 255), 0)           # Galle and Lassell are fainter than one step of the picture: they get that one
        colour = (.40, .35, .32)
    out = np.empty((m, n, 4)); out[..., :3] = colour; out[..., 3] = np.exp(-tau); return Image.fromarray((out * 255 + .5).astype(np.uint8))


def main():
    p = argparse.ArgumentParser(); p.add_argument("albedo", type=pathlib.Path); p.add_argument("ids", nargs="*"); p.add_argument("--out", type=pathlib.Path, default=pathlib.Path("examples/solar")); o = p.parse_args()
    lat = 90 - (np.arange(H) + .5) * 180 / H
    for key in o.ids or ("uranus", "neptune"):
        disc = spectrum(o.albedo, key); rng = np.random.default_rng(1989 if key == "neptune" else 2024); c, cover = (uranus if key == "uranus" else neptune)(disc, lat, rng); to = o.out / key; to.mkdir(parents=True, exist_ok=True)
        c = c[:, None, :] * (1 - cover[..., None]) + CLOUD * cover[..., None]; s = np.where(c < .0031308, 12.92 * c, 1.055 * np.maximum(c, 1e-6) ** (1 / 2.4) - .055)
        s = np.clip(s * 255 + rng.random((H, W, 1)) - .0, 0, 255).astype(np.uint8)          # the grain keeps a smooth planet from breaking into steps
        Image.fromarray(s).save(to / "color.jpg", quality=90, subsampling=0); r = rings(key, *((41000, 52000) if key == "uranus" else (40000, 64000))); r.save(to / "rings.png")
        print(key, "disc, linear sRGB", disc.round(3), "red over blue", round(disc[0] / disc[2], 3), [f"{f.name} {f.stat().st_size // 1024} KB" for f in sorted(to.glob("*.*"))])


if __name__ == "__main__":
    main()
