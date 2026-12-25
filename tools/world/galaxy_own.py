#!/usr/bin/env python3
"""Discs of famous galaxies from photographs of their own: examples/world/galaxies/own/<key>.webp, laid flat, and the photographs for the cards.

    python3 tools/world/galaxy_own.py --raw DIR [key ...]

DIR/own/<file>.webp are the photographs from Wikimedia Commons, 900 pixels wide, DIR/photos/ the smaller ones of the cards, galaxy_photos.json their
authors and licences; --photos: only those. galaxies.bin is read for the tilt: from the side of the Earth a disc looks as on its photograph. What the frame does not hold is taken from the
other side of the nucleus, for arms come in pairs, and else from the mean light at that distance.
"""
import json, math, shutil, struct, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]; OUT = ROOT / "examples/world/galaxies"
SIDE, EDGE = 640, 1.18
# key: photograph, nucleus (shares of the width and the height), angle of the long axis on the picture, degrees from the right to the top, half of it in shares of the width.
DISCS = {
    "m31": ("M31-Andromede-16-09-2023-Hamois.jpg", .563, .490, 157, .42), "m33": ("M33.jpg", .507, .480, 110, .40), "m51": ("Messier51 sRGB.jpg", .387, .486, 170, .50),
    "m81": ("M81.jpg", .527, .471, 137, .42), "m83": ("Messier83 - Heic1403a.jpg", .473, .503, 20, .60), "m100": ("Messier 100 and Supernova SN 2006X.jpg", .500, .513, 148, .32),
 "ngc-4258": ("Messier 106 visible and infrared composite.jpg", .497, .449, 33, .70), "ngc-6946": ("SpiralGalaxy NGC6946.jpg", .490, .498, 81, .47),
    "ic-342": ("Spiral Galaxy IC 342 (noao0703a).jpg", .507, .458, 49, .50), "smc": ("SMC - Noirlab2030b.jpg", .510, .530, 0, .44),
    "ngc-4826": ("Blackeyegalaxy.jpg", .508, .460, 50, .90), "ngc-7479": ("Caldwell 44.jpg", .428, .453, 41, .55), "ngc-1300": ("Hubble2005-01-barred-spiral-galaxy-NGC1300.jpg", .487, .485, 152, .42),
    "ngc-4579": ("M58s (visible).jpg", .500, .482, 159, .30), "ngc-5055": ("M63s.jpg", .460, .410, 10, .30),
    "ngc-3627": ("M66 Galaxy from the Mount Lemmon SkyCenter Schulman Telescope courtesy Adam Block.jpg", .473, .511, 106, .30), "ngc-4501": ("M88s.jpg", .500, .523, 11, .235), "ngc-4548": ("M91s.jpg", .483, .500, 153, .25),
    "ngc-4254": ("M99s.jpg", .477, .567, 160, .22), "ngc-1068": ("Messier 77 spiral galaxy by HST.jpg", .483, .445, 149, .60),
    "ngc-4725": ("N4725s.jpg", .497, .537, 50, .33), "ngc-3368": ("NGC 3368 ESO.jpg", .473, .520, 78, .46), "ngc-1097": ("NGC1097 - ESO - eso0438d.jpg", .469, .477, 40, .60), "ngc-1566": ("NGC1566 - Noirlab2208a.jpg", .490, .481, 120, .29),
    "ngc-1672": ("NGC1672 - Iotw2205a.jpg", .483, .483, 160, .30), "ngc-2403": ("NGC2403 Galaxy from the Mount Lemmon SkyCenter Schulman Telescope courtesy Adam Block.jpg", .490, .470, 28, .36), "ngc-7331": ("NGC7331Visible.jpg", .517, .473, 77, .44),
    "ngc-2442": ("Ngc2442 potw.jpg", .507, .504, 60, .24), "ngc-628": ("PESSTO Snaps Supernova in Messier 74.jpg", .503, .507, 0, .56), "ngc-1365": ("Phot-08a-99-hires.jpg", .460, .490, 122, .52),
    "ngc-300": ("Phot-18a-02-hires.jpg", .457, .541, 18, .33), "ngc-7424": ("Phot-33c-04-fullres.jpg", .580, .503, 89, .48), "ngc-1313": ("Phot-43a-06.jpg", .533, .540, 110, .37), "ngc-1398": ("Ribbons and pearls NGC 1398.jpg", .493, .497, 7, .50),
    "ngc-1232": ("Spiral Galaxy NGC 1232.jpg", .513, .505, 141, .29), "ngc-1637": ("Spiral galaxy NGC 1637.jpg", .503, .470, 123, .29), "ngc-3351": ("The VLT goes lion hunting.jpg", .503, .500, 12, .46),
    "ngc-1187": ("VLT image of the spiral galaxy NGC 1187.jpg", .460, .477, 35, .36), "eso-350-40": ("Cartwheel Galaxy.jpg", .707, .500, 75, .315), "pgc-54559": ("Hoag's object.jpg", .523, .478, 90, .325), "ngc-6744": ("Wide Field Imager view of a Milky Way look-alike NGC 6744.jpg", .483, .500, 18, .37)}
# What is not of the disc: key: circles, x and y in shares of the width, radius.
ASIDE = {"m51": [(.84, .24, .15)], "m31": [(.487, .507, .035), (.4833, .20, .018)], "smc": [(.83, .09, .08), (.20, .15, .03)], "ngc-1097": [(.76, .14, .07)], "ngc-1566": [(.34, .145, .06)], "ngc-1672": [(.11, .36, .03)], "ngc-3627": [(.53, .31, .035)]}

RINGS = "eso-350-40", "pgc-54559"         # their edge is all of knots, nothing is taken out


def rows():
    """Key to the row of galaxies.bin: tilt as drawn, kind."""
    b = (OUT / "galaxies.bin").read_bytes(); out = {}; find = json.loads((OUT / "facts/find.json").read_text(encoding="utf-8")); find = dict(zip(find["names"], find["rows"]))
    first = json.loads((OUT / "galaxies.json").read_text(encoding="utf-8"))["rows"]
    for key in DISCS:
        i = first.index(key) if key in first else find[key.replace("-", "")]; q = b[16 + i * 12:][:12]; kind, q = q[9] >> 6, (q[10] & 127) / 127
        thin = .35 if kind == 2 else .13; out[key] = (kind, math.sqrt(max((q * q - thin * thin) / (1 - thin * thin), .012)))
    return out


def disc(path, key, x0, y0, angle, half, c):
    import numpy as np
    from PIL import Image
    from scipy.ndimage import binary_dilation, gaussian_filter, map_coordinates, median_filter
    im = Image.open(path).convert("RGB"); a = np.asarray(im, np.float32) / 255; W, H = im.size
    # Foreground stars: small and brighter than what is around them.
    calm = np.stack([median_filter(a[..., i], 13) for i in range(3)], -1); peak = a.max(-1) - calm.max(-1); y, x = np.mgrid[:H, :W]; t = math.radians(angle)
    dx, dy = x - x0 * W, y0 * H - y; u, v = (dx * math.cos(t) + dy * math.sin(t)) / (half * W), (dy * math.cos(t) - dx * math.sin(t)) / (half * W * max(c, .2)); r = np.hypot(u, v)
    warm = a[..., 0] - a[..., 2] - (calm[..., 0] - calm[..., 2]); star = ((peak > .30) & (r > .25)) | ((peak > .12) & (warm > .05) & (r > .3)) | ((peak > .12) & (r > .85)) | ((a.min(-1) > .8) & (r > .3))
    if key == "ic-342": star |= binary_dilation((a[..., 0] - a[..., 2] > .2) & (r > .42), iterations=9)       # behind the dust of our own Galaxy: its large orange stars
    for p, q, w in ASIDE.get(key, []): star |= np.hypot(x - p * W, y - q * W) < w * W
    star = np.zeros_like(star) if key in RINGS else binary_dilation(star, iterations=3); hold = (~star).astype(np.float32); wide = np.zeros_like(a); todo = star.copy()
    for s in (5, 12, 30):
        k = gaussian_filter(hold, s); near = np.stack([gaussian_filter(a[..., i] * hold, s) for i in range(3)], -1) / np.maximum(k, 1e-4)[..., None]; use = todo & (k > .12); wide[use] = near[use]; todo &= ~use
    soft = gaussian_filter(star.astype(np.float32), 1.2)[..., None]; a = a * (1 - soft) + np.where(star[..., None], wide, a) * soft
    v, u = np.mgrid[:SIDE, :SIDE]; u, v = ((u + .5) / SIDE * 2 - 1) * EDGE, ((v + .5) / SIDE * 2 - 1) * EDGE; r = np.hypot(u, v)
    def taken(u, v):
        X = x0 * W + (u * math.cos(t) - v * c * math.sin(t)) * half * W; Y = y0 * H - (u * math.sin(t) + v * c * math.cos(t)) * half * W
        edge = np.minimum(np.minimum(X, W - 1 - X), np.minimum(Y, H - 1 - Y)); o = np.stack([map_coordinates(a[..., i], [Y, X], order=1, mode="nearest") for i in range(3)], -1)
        return o, np.clip(edge / (.05 * W), 0, 1) * (edge > 0) * (o.max(-1) > .004)
    one, k1 = taken(u, v); two, k2 = taken(-u, -v); k2 = k2 * (1 - k1); known = (k1 + k2)[..., None]; o = one * k1[..., None] + two * k2[..., None]
    ring = np.clip((r * 40).astype(int), 0, 66); mean = np.zeros((67, 3), np.float32); last = None
    for i in range(67):
        m = ring == i; w = (k1 + k2)[m]
        if w.sum() > .15 * max(m.sum(), 1): last = (o[m]).sum(0) / w.sum(); mean[i] = last
        else: mean[i] = mean[i - 1] * .93 if i else 0
    o += (1 - known) * np.stack([np.interp(r * 40 - .5, np.arange(67), mean[:, i]) for i in range(3)], -1)
    rim = np.clip((1.16 - r) / .32, 0, 1)[..., None]; band = (r > 1.02) & (r < 1.16); back = np.percentile(o[band], 40, axis=0)
    o = np.clip(o - back * .92 - .006, 0, 1) * (rim * rim * (3 - 2 * rim)); mid = r < .9
    # As the common pictures are: the colours a little stronger than in the dark room, the brightest just below the top.
    o *= .95 / max(np.percentile(o[mid].max(-1), 99.3), .3); g = o.mean(-1, keepdims=True); o = np.clip(g + (o - g) * 1.12, 0, 1)
    return Image.fromarray((o * 255 + .5).astype(np.uint8))


def photos(raw):
    """Pictures for the cards and photos.json: key of the page: file, author, licence, name on Commons, width over height."""
    from PIL import Image
    import re
    to = OUT / "photos"; to.mkdir(exist_ok=True); book = json.loads((OUT / "facts/find.json").read_text(encoding="utf-8")); row = dict(zip(book["names"], book["rows"]))
    first = json.loads((OUT / "galaxies.json").read_text(encoding="utf-8"))["rows"]; parts, out, lost = {}, {}, []
    def key(i):     # as call() of book.js
        if i < len(first): return first[i]
        q = parts.setdefault(i // 512, json.loads((OUT / f"facts/{i // 512}.json").read_text(encoding="utf-8"))) ; n = q["r"][i % 512][q["k"].index("n")]
        best = next((x for x in n if re.match(r"(NGC|IC) \d", x)), None) or next((x for x in n if re.match(r"(M|UGC|ESO|DDO|PGC) \d", x)), None) or n[0]
        return re.sub(r"[^a-z0-9]+", "-", best.lower()).strip("-")
    for name, (file, free, by) in json.loads((Path(__file__).with_name("galaxy_photos.json")).read_text(encoding="utf-8")).items():
        i = first.index("lmc") if name == "LMC" else row.get(re.sub(r"[^a-z0-9]", "", name.lower()))
        if i is None: lost.append(name); continue
        k = key(i); im = Image.open(raw / "photos" / f"{file}.webp").convert("RGB"); w, h = im.size
        if name == "NGC 1350": im = im.crop((0, 0, w, int(h * .80)))          # words under the picture
        if name == "NGC 5907": im = im.crop((int(w * .04), int(h * .06), int(w * .96), int(h * .80)))
        im.save(to / f"{k}.webp", quality=80, method=6); out[k] = [f"{k}.webp", by, free, file, round(im.width / im.height, 3)]
    for f in to.glob("*.webp"):
        if f.stem not in out: f.unlink()
    (OUT / "photos.json").write_text("{\n" + ",\n".join(f"{json.dumps(k)}:{json.dumps(v, ensure_ascii=False, separators=(',', ':'))}" for k, v in out.items()) + "\n}\n", encoding="utf-8")
    print(len(out), "photographs,", sum(f.stat().st_size for f in to.glob("*.webp")) // 1024, "KB; not in the book:", ", ".join(lost) or "none")


def main():
    raw = Path(sys.argv[sys.argv.index("--raw") + 1]); only = [a for a in sys.argv[1:] if a in DISCS]; (OUT / "own").mkdir(exist_ok=True); tilt = rows()
    if "--photos" in sys.argv: return photos(raw)
    for key, (name, *q) in DISCS.items():
        if only and key not in only: continue
        if tilt[key][0] == 1: sys.exit(f"{key} is drawn as a ball")
        disc(next(f for f in (raw / d / f"{name}.webp" for d in ("own", "photos")) if f.exists()), key, *q, tilt[key][1]).save(OUT / "own" / f"{key}.webp", quality=84, method=6)
    if not only:
        photos(raw)
        for f in (OUT / "own").glob("*.webp"):
            if f.stem not in DISCS: f.unlink()
        (OUT / "own/list.json").write_text(json.dumps(sorted(DISCS)) + "\n", encoding="utf-8")
    print(len(list((OUT / "own").glob("*.webp"))), "discs of their own,", sum(f.stat().st_size for f in (OUT / "own").glob("*.webp")) // 1024, "KB")


if __name__ == "__main__":
    if "--raw" not in sys.argv: sys.exit(__doc__)
    main()
