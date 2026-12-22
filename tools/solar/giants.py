#!/usr/bin/env python3
"""Maps of the giant planets, their rings and the Sun for examples/solar/solar.js.

    python3 tools/solar/giants.py CELESTIA COSMOS STELLATA STELLARIUM --rings RINGS [--out examples/solar] [id ...]

The four arguments are checkouts of CelestiaProject/CelestiaContent, dhruvin-sarkar/Cosmos,
alexmensch/stellata and Stellarium/stellarium. Writes <id>/color.jpg (equirectangular, 180 W at the
left edge) and <id>/rings.png (one row; colour, and in alpha the share of light that passes straight
through; radii from the inner to the outer edge named in bodies.json, `view.rings`). RINGS is a folder with
two files of NASA: COUVIS_8001/data/UVIS_HSP_2008_231_BETCEN_I_TAU01KM.TAB of the PDS Ring-Moon Systems Node and PIA08389.jpg
of the Photojournal. Sources, authors and licences: examples/solar/CREDITS.md.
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


OCCULTATION = "UVIS_HSP_2008_231_BETCEN_I_TAU01KM.TAB"
MOSAIC = "PIA08389.jpg"


def saturn(src, to, n=8192):
    """Alpha is measured: the normal optical depth from the occultation of Beta Centauri by the rings (Cassini UVIS, 1 km steps, star 66.7 degrees above
    the rings). The tint comes from Cassini's natural colour mosaic. That one shows the unlit side, so its brightness is not used: ours is a rule."""
    lo, hi = 74510, 140390; km = lo + (np.arange(n) + .5) / n * (hi - lo); f = np.array([[float(v) for v in l.split(",")[:5]] for l in open(src["rings"] / OCCULTATION) if l.strip()]); f = f[f[:, 4] > -1]
    cell = np.floor((f[:, 0] - lo) / (hi - lo) * n).astype(int); ok = (cell >= 0) & (cell < n); count = np.bincount(cell[ok], minlength=n); a = np.bincount(cell[ok], np.exp(-np.maximum(f[ok, 4], 0)), n) / np.maximum(count, 1); a = np.interp(km, km[count > 0], a[count > 0])
    m = np.asarray(Image.open(src["rings"] / MOSAIC).convert("RGB")).astype(np.float32); h = len(m); m = m[int(h * .3):max(int(h * .7), 1)].mean(0)
    # Column to radius by the Colombo, Maxwell and Huygens gaps and the outer edge of ring A: 6.3 km a column, the same all the way.
    at = np.polyval(np.polyfit([952, 2488, 7284, 10310], [77840, 87485, 117700, 136775], 1), np.arange(m.shape[0]))
    lit = (m[:, 1] > 20) & (at < 136700); k = np.exp(-.5 * (np.arange(-60, 61) / 20) ** 2); smooth = np.stack([np.convolve(m[:, i] * lit, k, "same") for i in range(3)], 1); good = np.convolve(lit, k, "same") > k.sum() * .3
    tint = (smooth[good] / smooth[good].max(1, keepdims=True)) ** .6; tint          # light that has worked its way through the dense rings is redder than the lit side
    tint = np.stack([np.interp(km, at[good], tint[:, i]) for i in range(3)], 1); rgb = tint * (.86 + .14 * (1 - a))[:, None]
    Image.fromarray((np.clip(np.concatenate([rgb, a[:, None]], 1), 0, 1) * 255 + .5).astype(np.uint8)[None]).save(to / "rings.png"); return lo / KM["saturn"], hi / KM["saturn"]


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
    p = argparse.ArgumentParser(); [p.add_argument(n, type=pathlib.Path) for n in ("celestia", "cosmos", "stellata", "stellarium")]; p.add_argument("--rings", type=pathlib.Path, help="folder with the two files of Saturn's rings"); p.add_argument("ids", nargs="*"); p.add_argument("--out", type=pathlib.Path, default=pathlib.Path("examples/solar")); o = p.parse_args(); src = vars(o)
    for key in o.ids or MAPS:
        to = o.out / key; to.mkdir(parents=True, exist_ok=True); colour(key, src, to); r = saturn(src, to) if key == "saturn" else narrow(key, src, to, 41000, 52000, (.32, .32, .33)) if key == "uranus" else narrow(key, src, to, 40000, 64000, (.42, .36, .33), 30) if key == "neptune" else ""
        print(key, r, sum(f.stat().st_size for f in to.glob("*.*")) // 1024, "KB")
