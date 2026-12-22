#!/usr/bin/env python3
"""Maps of the giant planets, their rings and the Sun for examples/solar/solar.js.

    python3 tools/solar/giants.py CELESTIA COSMOS STELLATA STELLARIUM [--out examples/solar] [id ...]

The four arguments are checkouts of CelestiaProject/CelestiaContent, dhruvin-sarkar/Cosmos,
alexmensch/stellata and Stellarium/stellarium. Writes <id>/color.jpg (equirectangular, 180 W at the
left edge) and <id>/rings.png (one row; colour, and in alpha the share of light that passes straight
through; radii from the inner to the outer edge named in bodies.json, `view.rings`). Sources, authors
and licences: docs/solar.md.
"""
import argparse, pathlib
import numpy as np
from PIL import Image
from globes import round_poles

Image.MAX_IMAGE_PIXELS = None
# file, contrast around the mean, power (the published maps are lighter than the planet's own reflectance)
MAPS = {
    "jupiter": ("celestia", "textures/hires/jupiter.jpg", 1.15, 1.35),
    "saturn": ("celestia", "textures/hires/saturn.jpg", 1.05, 1.25),
    "uranus": ("cosmos", "public/textures/uranus/color_hd_4k.jpg", 1.0, 1.0),
    "neptune": ("cosmos", "public/textures/neptune/color_hd_4k.jpg", 1.0, 1.0),
    "sun": ("stellarium", "textures/sun.webp", 1.0, 1.0),
}
KM = {"saturn": 60268, "uranus": 25559, "neptune": 24764}


def colour(key, src, to):
    where, name, contrast, power = MAPS[key]; a = np.asarray(Image.open(src[where] / name).convert("RGB").resize((4096, 2048), Image.LANCZOS)).astype(np.float32) / 255
    if key != "sun": a = np.clip(round_poles(a), 0, 1)
    m = a.mean((0, 1)); a = np.clip(m + (a - m) * contrast, 0, 1) ** power
    Image.fromarray((a * 255 + .5).astype(np.uint8)).save(to / "color.jpg", quality=88, subsampling=0)


def saturn(src, to, n=8192):
    d = src["stellata"] / "data/textures/src"; c = np.array([[float(x) for x in l.split()] for l in open(d / "rings-color-bjj.txt") if l.strip()]); t = np.array([float(l) for l in open(d / "rings-transparency-bjj.txt") if l.strip()])
    m = len(t); x = (np.arange(n) + .5) / n * m; k = np.arange(m) + .5; rgb = np.stack([np.interp(x, k, c[:, i]) for i in range(3)], 1); a = np.interp(x, k, t)
    y = rgb @ [.3, .59, .11]; rgb = (y[:, None] + (rgb - y[:, None]) * .35) * [1.0, .935, .83]                  # the noise of its faint parts is purple; the tone is Cassini's natural colour
    Image.fromarray((np.clip(np.concatenate([rgb, a[:, None]], 1), 0, 1) * 255 + .5).astype(np.uint8)[None]).save(to / "rings.png"); return 74510 / KM["saturn"], 140390 / KM["saturn"]


def narrow(key, src, to, lo, hi, colour, boost=1, n=8192):
    """Rings given as centre, width and optical depth. A ring narrower than a texel keeps its share of the light.
    Neptune's are thinner than any screen can show: `boost` thickens them, and its caption says so."""
    tau = np.zeros(n); km = lo + (np.arange(n) + .5) / n * (hi - lo); step = (hi - lo) / n
    for l in open(src["stellata"] / f"data/textures/src/rings-{key}.tsv"):
        if l[0] == "#" or l.startswith("ring\t"): continue
        name, r, w, t = l.split("\t")[:4]; r, w, t = float(r), float(w), float(t)
        cover = np.clip((np.minimum(km + step / 2, r + w / 2) - np.maximum(km - step / 2, r - w / 2)) / step, 0, 1); tau = np.maximum(tau, cover * t * boost)
    a = np.exp(-tau); out = np.zeros((1, n, 4)); out[0, :, :3] = colour; out[0, :, 3] = a
    Image.fromarray((np.clip(out, 0, 1) * 255 + .5).astype(np.uint8)).save(to / "rings.png"); return lo / KM[key], hi / KM[key], float(tau.max())


if __name__ == "__main__":
    p = argparse.ArgumentParser(); [p.add_argument(n, type=pathlib.Path) for n in ("celestia", "cosmos", "stellata", "stellarium")]; p.add_argument("ids", nargs="*"); p.add_argument("--out", type=pathlib.Path, default=pathlib.Path("examples/solar")); o = p.parse_args(); src = vars(o)
    for key in o.ids or MAPS:
        to = o.out / key; to.mkdir(parents=True, exist_ok=True); colour(key, src, to); r = saturn(src, to) if key == "saturn" else narrow(key, src, to, 41000, 52000, (.32, .32, .33)) if key == "uranus" else narrow(key, src, to, 40000, 64000, (.42, .36, .33), 30) if key == "neptune" else ""
        print(key, r, sum(f.stat().st_size for f in to.glob("*.*")) // 1024, "KB")
