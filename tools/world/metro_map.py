#!/usr/bin/env python3
"""Great cities of metro_told, side by side: how many live where, where they go, and pieces of what is built at three prices of the ground.
metro_map.py OUT.jpg "TITLE=FILE.json" ...      (needs Pillow and numpy)"""
import json, sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

def font(size, bold=False):
    for name in ("DejaVuSans-Bold.ttf" if bold else "DejaVuSans.ttf", "LiberationSans-Regular.ttf"):
        try: return ImageFont.truetype(name, size)
        except OSError: pass
    return ImageFont.load_default()

SIDE, GAP, HEAD = 620, 26, 132
def mix(a, b, t): return np.asarray(a, float) * (1 - t[..., None]) + np.asarray(b, float) * t[..., None]
def said(v): return f"{v / 1e6:.1f} млн".replace(".", ",") if v >= 1e6 else f"{v / 1e3:.0f} тыс." if v >= 1e4 else f"{v:.0f}"

def panel(title, d):
    n, c = d["n"], d["c"]; get = lambda k: np.array(d[k], float).reshape(n, n)[::-1]
    heads, wet, high = get("heads"), get("wet"), get("high")
    # Cut to the city.
    ys, xs = np.nonzero((heads > heads.max() * .004) | (get("comes") > get("comes").max() * .02)); m = 3; half = max(xs.max() - xs.min(), ys.max() - ys.min()) // 2 + m; cx, cy = (xs.max() + xs.min()) // 2, (ys.max() + ys.min()) // 2; half = min(half, n // 2); cx = min(max(cx, half), n - half); cy = min(max(cy, half), n - half); box = (slice(cy - half, cy + half), slice(cx - half, cx + half))
    up = lambda a, how=Image.BICUBIC: np.asarray(Image.fromarray(a[box].astype("f4")).resize((SIDE, SIDE), how))
    h = up(high); gy, gx = np.gradient(h); shade = np.clip(1 + (gx + gy) * 12 / max(h.max() - h.min(), 1), .82, 1.12); img = mix((206, 200, 178), (176, 176, 160), np.clip((h - h.min()) / max(np.ptp(h), 1), 0, 1)) * shade[..., None]
    t = np.clip(up(heads) / max(heads.max(), 1), 0, 1) ** .6; a = np.clip(t * 5, 0, 1) * .95; ramp = mix((246, 214, 150), (150, 40, 30), np.clip(t, 0, 1)); img = img * (1 - a[..., None]) + ramp * a[..., None]
    built = get("built") > .3
    for part, tint in ((get("works"), (70, 66, 74)), (get("desk") + get("shop"), (62, 84, 150))): a = np.clip((up(np.where(built & (heads < heads.max() * .02), part, 0)) - .3) * 2.4, 0, 1) * .9; img = img * (1 - a[..., None]) + np.array(tint) * a[..., None]
    w = np.clip(up((wet > 0).astype(float)) * 4 - 1.5, 0, 1); img = img * (1 - w[..., None]) + np.array((92, 138, 160)) * w[..., None]; pic = Image.fromarray(np.clip(img, 0, 255).astype("u1")); q = ImageDraw.Draw(pic)
    top = max(z[2] for z in d["centres"]) if d["centres"] else 1; scale = SIDE / (2 * half * c)
    for x, y, comes, kinds, *_ in d["centres"][:14]:
        X = (x / c + n / 2 - (cx - half)) * scale * c; Y = (n / 2 - y / c - (cy - half)) * scale * c; r = 5 + 20 * (comes / top) ** .5; q.ellipse((X - r, Y - r, X + r, Y + r), outline=(255, 255, 255), width=4); q.ellipse((X - r - 2, Y - r - 2, X + r + 2, Y + r + 2), outline=(30, 30, 40), width=2)
    km = 2 * half * c / 1000; bar = next(b for b in (10, 5, 2, 1, .5, .2, .1) if b < km * .4); L = bar * 1000 * scale; q.rectangle((16, SIDE - 26, 16 + L, SIDE - 20), fill=(20, 20, 30)); q.text((16, SIDE - 52), f"{bar:g} км".replace(".", ","), font=font(20), fill=(20, 20, 30))
    out = Image.new("RGB", (SIDE, SIDE + HEAD + 214), (250, 249, 245)); out.paste(pic, (0, HEAD)); q = ImageDraw.Draw(out); q.text((0, 4), title, font=font(29, True), fill=(20, 20, 30)); far = [min(((a[0] - b[0]) ** 2 + (a[1] - b[1]) ** 2) ** .5 for j, b in enumerate(d["centres"]) if j != i) for i, a in enumerate(d["centres"])] if len(d["centres"]) > 1 else []
    k = len(d["centres"]); word = "центр" if k % 10 == 1 and k % 100 != 11 else "центра" if 1 < k % 10 < 5 and not 10 < k % 100 < 20 else "центров"
    q.text((0, 46), f"{said(d['people'])} жителей на {d['km2']:.1f} км², {k} {word}".replace(".", ",").replace("тыс,", "тыс."), font=font(21), fill=(60, 60, 70)); q.text((0, 76), f"без окон {d['blind'] * 100:.0f} %, залы {d['halls'] * 100:.0f} % участков, {d['room']:.0f} м² на жителя", font=font(21), fill=(60, 60, 70))
    # Three pieces of what is built: at the edge, in the middle of the scale, at the dearest place where many live.
    floor, H = np.array(d["floor"]), np.array(d["heads"]); live = H > 0; order = np.argsort(floor[live]); mass = np.cumsum(H[live][order]); prices = floor[live][order]
    for i, part in enumerate((.1, .5, .97)):
        at = prices[min(np.searchsorted(mass, part * mass[-1]), len(prices) - 1)]; v = min(d["weaves"], key=lambda z: abs(np.log(z["price"] / at))); a = np.array(v["high"], float).reshape(v["n"], v["n"]); a = np.tile(a, (2, 2)); t = np.clip(a / 14, 0, 1); rgb = np.where(a[..., None] > 0, mix((236, 206, 158), (120, 48, 40), t), np.array((150, 172, 128.))); rgb = np.clip(rgb, 0, 255).astype("u1"); s = 168; out.paste(Image.fromarray(rgb).resize((s, s), Image.NEAREST), (i * (s + 58), SIDE + HEAD + 8)); q.text((i * (s + 58) - 8 * (i > 0), SIDE + HEAD + 180), ("край", "середина", "дорого")[i] + f", до {int(a.max())} эт.", font=font(15), fill=(60, 60, 70))
    return out

if __name__ == "__main__":
    if len(sys.argv) < 3: sys.exit(__doc__)
    all_ = [panel(*[f(v) for f, v in zip((str, lambda p: json.load(open(p))), a.split("=", 1))]) for a in sys.argv[2:]]; cols = min(4, len(all_)) if len(all_) != 6 else 3; rows = -(-len(all_) // cols); W, H = all_[0].size
    page = Image.new("RGB", (cols * W + (cols + 1) * GAP, rows * H + (rows + 1) * GAP), (250, 249, 245))
    for i, p in enumerate(all_): page.paste(p, (GAP + i % cols * (W + GAP), GAP + i // cols * (H + GAP)))
    page.save(sys.argv[1], quality=90)
