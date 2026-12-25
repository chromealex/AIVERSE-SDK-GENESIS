#!/usr/bin/env python3
"""Plans of towns side by side from the JSON of city_told (docs/city.md).

city_map.py out.png told.json[=title|line of text] ...      a row for every people: the years small, the last one large
--one out.png told.json YEAR [metres]                       one plan alone, close up
--sheet out.png columns told.json[=title|line/line] ...     the last year of each, small; a name without a file is written out as text alone
"""
import json, math, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont

S = 2  # drawn that much larger and brought down
FACE = "/usr/share/fonts/truetype/dejavu/DejaVuSans%s.ttf"
font = lambda size, bold=False: ImageFont.truetype(FACE % ("-Bold" if bold else ""), size)
INK, PAPER = (232, 228, 218), (20, 23, 28)
#        home            shop            works           store          hall            holy            quay            well            heap         depot
USE = [(205, 170, 130), (226, 122, 74), (120, 98, 150), (92, 128, 92), (232, 200, 84), (245, 240, 225), (120, 86, 60), (70, 150, 215), (200, 120, 90), (92, 128, 92)]
WEALTH = [(158, 138, 118), (206, 174, 134), (228, 210, 176)]


def ground(d):
    n, c = d["n"], d["c"]; im = Image.new("RGB", (n, n)); px = im.load(); h, w = d["high"], d["wet"]
    for y in range(n):
        for x in range(n):
            i = y * n + x; a = h[y * n + min(n - 1, x + 1)] - h[y * n + max(0, x - 1)]; b = h[min(n - 1, y + 1) * n + x] - h[max(0, y - 1) * n + x]
            l = max(.55, min(1.35, 1 + (-a + b) / (2 * c) * 1.9))
            if w[i] > 0: q = min(1, w[i] / 45); col = (74 - 40 * q, 120 - 58 * q, 150 - 54 * q); l = 1 + (l - 1) * .5
            else: q = min(1, h[i] / 45); col = (112 + 34 * q, 124 + 14 * q, 86 + 14 * q)
            px[x, n - 1 - y] = tuple(int(max(0, min(255, v * l))) for v in col)
    return im


def plan(d, p, size, span, mid):
    W = size * S; k = W / span; n, c = d["n"], d["c"]; cx, cy = mid
    X = lambda x: (x - cx) * k + W / 2; Y = lambda y: W / 2 - (y - cy) * k
    half = n * c / 2; g = d["_g"]; px = lambda v: v / c; box = (px(cx - span / 2 + half), px(half - cy - span / 2), px(cx + span / 2 + half), px(half - cy + span / 2))
    im = g.transform((W, W), Image.Transform.EXTENT, box, Image.Resampling.BICUBIC); dr = ImageDraw.Draw(im, "RGBA")
    def rect(x, y, t, w, h, **a):
        co, s = math.cos(t), math.sin(t); dr.polygon([(X(x + co * u * w / 2 - s * v * h / 2), Y(y + s * u * w / 2 + co * v * h / 2)) for u, v in ((-1, -1), (1, -1), (1, 1), (-1, 1))], **a)
    for v in d["vents"]:
        for r, a in ((150, 26), (90, 34), (45, 60), (14, 200)): dr.ellipse((X(v[0] - r), Y(v[1] + r), X(v[0] + r), Y(v[1] - r)), fill=(255, 140, 60, a))
    way = (196, 182, 152, 255)
    for ax, ay, bx, by, w, br in p["streets"]:
        lw = max(1, w * k); dr.line((X(ax), Y(ay), X(bx), Y(by)), fill=(150, 112, 78, 255) if br else way, width=int(round(lw)))
        if lw > 3: dr.ellipse((X(bx) - lw / 2, Y(by) - lw / 2, X(bx) + lw / 2, Y(by) + lw / 2), fill=way); dr.ellipse((X(ax) - lw / 2, Y(ay) - lw / 2, X(ax) + lw / 2, Y(ay) + lw / 2), fill=way)
    for s in p["squares"]:
        col = (222, 208, 172, 255 if d["who"] != "swim" else 90)
        if s[5]: dr.ellipse((X(s[0] - s[3] / 2), Y(s[1] + s[4] / 2), X(s[0] + s[3] / 2), Y(s[1] - s[4] / 2)), fill=col)
        else: rect(*s[:5], fill=col)
    B = sorted(p["blocks"], key=lambda b: b[5])
    for b in B:
        if b[6] == 7: continue
        z = b[5] * 1.1; rect(b[0] + z, b[1] - z, b[2], b[3], b[4], fill=(0, 0, 0, 70))
    for b in B:
        x, y, t, w, h, s, use, rich = b[:8]
        if use == 7: r = max(1.6, 1.6 * k); dr.ellipse((X(x) - r, Y(y) - r, X(x) + r, Y(y) + r), fill=USE[7]); continue
        col = WEALTH[rich] if use == 0 else USE[use]; l = min(1.12, .74 + .075 * s); rect(x, y, t, w, h, fill=tuple(int(min(255, v * l)) for v in col), outline=(40, 32, 28, 190) if k > 1.5 else None)
        if len(b) > 10 and b[10]: rect(x, y, t, w * .42, h * .42, fill=(96, 78, 58, 255))
    e = p["heap"]
    if e["n"] and e["levels"]:
        m, q = e["n"], e["c"]; L = np.array(e["levels"], dtype=np.float32).reshape(m, m)[::-1]; ys, xs = np.nonzero(L); y0, y1, x0, x1 = max(0, ys.min() - 2), min(m, ys.max() + 3), max(0, xs.min() - 2), min(m, xs.max() + 3)
        w, h = int((x1 - x0) * q * k), int((y1 - y0) * q * k); fine = np.asarray(Image.fromarray(L[y0:y1, x0:x1], "F").resize((w, h), Image.Resampling.BICUBIC)); gy, gx = np.gradient(fine * 2.2 * k); sh = np.clip(1 + .30 * gx + .30 * gy, .45, 1.45)[..., None]; u = np.clip(fine / L.max(), 0, 1)[..., None]
        step = np.where(np.abs(fine % 3 - 1.5) < .10, .86, 1.)[..., None]; col = np.clip((np.array([92, 52, 66]) + u * np.array([140, 104, 34])) * sh * step, 0, 255).astype(np.uint8); mask = Image.fromarray((np.clip((fine - .45) * 6, 0, 1) * 255).astype(np.uint8))
        im.paste(Image.fromarray(col), (int(X((x0 - m / 2) * q)), int(Y((m / 2 - y0) * q))), mask); dr = ImageDraw.Draw(im, "RGBA")
    for l in p["walls"]:
        wet = lambda x, y: d["wet"][min(n - 1, max(0, int((y + half) / c))) * n + min(n - 1, max(0, int((x + half) / c)))] > .8
        for a, b in zip(l, l[1:] + l[:1]):
            if not wet((a[0] + b[0]) / 2, (a[1] + b[1]) / 2): dr.line((X(a[0]), Y(a[1]), X(b[0]), Y(b[1])), fill=(70, 58, 52, 255), width=max(2, int(4 * k)))
    if p["walls"]:
        for q in p["gates"]: r = max(3, 3.2 * k); dr.rectangle((X(q[0]) - r, Y(q[1]) - r, X(q[0]) + r, Y(q[1]) + r), fill=(240, 225, 180), outline=(50, 40, 36))
    bar = next(v for v in (500, 200, 100, 50, 20) if v < span * .4); y = W - 14 * S; dr.line((12 * S, y, 12 * S + bar * k, y), fill=(255, 255, 255, 255), width=2 * S); dr.text((12 * S, y - 17 * S), f"{bar} м", font=font(12 * S), fill=(255, 255, 255, 255))
    return im.resize((size, size), Image.Resampling.LANCZOS)


def about(d, p):
    a = [(b[0], b[1]) for b in p["blocks"] if b[6] != 7]; e = p["heap"]
    if e["n"] and e["levels"]: a = [((i % e["n"] + .5 - e["n"] / 2) * e["c"], (i // e["n"] + .5 - e["n"] / 2) * e["c"]) for i, v in enumerate(e["levels"]) if v]
    a = a or [(0, 0)]; x = sorted(q[0] for q in a); y = sorted(q[1] for q in a); m = len(a) - 1; lo, hi = int(m * .01), int(m * .99); return ((x[lo] + x[hi]) / 2, (y[lo] + y[hi]) / 2), max(x[hi] - x[lo], y[hi] - y[lo])


def load(f): d = json.load(open(f)); d["_g"] = ground(d); return d


def main(a):
    if a[0] == "--one":
        d = load(a[2]); p = min(d["plans"], key=lambda q: abs(q["year"] - float(a[3]))); m, w = about(d, p); plan(d, p, 1400, float(a[4]) if len(a) > 4 else w * 1.2, m).save(a[1]); return
    if a[0] == "--sheet":
        cols, size, items = int(a[2]), 460, a[3:]; h = size + 84; out = Image.new("RGB", (cols * (size + 16) + 16, ((len(items) + cols - 1) // cols) * (h + 10) + 16), PAPER); dr = ImageDraw.Draw(out)
        for i, f in enumerate(items):
            name, _, text = f.partition("="); title, _, text = text.partition("|"); x, y = 16 + i % cols * (size + 16), 12 + i // cols * (h + 10); dr.text((x, y), title, font=font(20, True), fill=INK)
            for j, l in enumerate(text.split("/")[:2]): dr.text((x, y + 28 + 20 * j), l, font=font(14), fill=(186, 182, 172))
            if not name: dr.rectangle((x, y + 74, x + size, y + 74 + size), outline=(70, 74, 80)); continue
            d = load(name); p = d["plans"][-1]; mid, w = about(d, p); span = max(260, min(w * 1.12, d["n"] * d["c"] * .98)); half = d["n"] * d["c"] / 2 - span / 2; out.paste(plan(d, p, size, span, tuple(max(-half, min(half, v)) for v in mid)), (x, y + 74))
        out.save(a[1]); return
    rows = []
    for f in a[1:]:
        name, _, text = f.partition("="); title, _, text = text.partition("|"); d = load(name); last = d["plans"][-1]; mid, w = about(d, last); span = max(320, min(w * 1.16, d["n"] * d["c"] * .98)); half = d["n"] * d["c"] / 2 - span / 2; mid = tuple(max(-half, min(half, v)) for v in mid)
        big, few = 820, d["plans"][:-1]; small = (big - 14) // 2; im = Image.new("RGB", (big + 14 + small, big + 92), PAPER); dr = ImageDraw.Draw(im); im.paste(plan(d, last, big, span, mid), (0, 92))
        for i, p in enumerate(few[:2]): im.paste(plan(d, p, small, span, mid), (big + 14, 92 + i * (small + 14))); dr.text((big + 24, 100 + i * (small + 14)), f"{p['year']:.0f}-й год, {p['people']:,} жителей".replace(",", " "), font=font(16, True), fill=(255, 255, 255), stroke_width=2, stroke_fill=(20, 20, 20))
        dr.text((12, 102), f"{last['year']:.0f}-й год, {last['people']:,} жителей".replace(",", " "), font=font(22, True), fill=(255, 255, 255), stroke_width=2, stroke_fill=(20, 20, 20)); dr.text((4, 6), title or d["who"], font=font(28, True), fill=INK)
        for i, l in enumerate(text.split("/")[:2]): dr.text((4, 44 + 21 * i), l, font=font(16), fill=(186, 182, 172))
        rows.append(im)
    w, h, cols = rows[0].width, rows[0].height, 2 if len(rows) > 1 else 1; out = Image.new("RGB", (cols * w + (cols + 1) * 22, ((len(rows) + cols - 1) // cols) * (h + 22) + 62), PAPER); dr = ImageDraw.Draw(out)
    for i, r in enumerate(rows): out.paste(r, (22 + i % cols * (w + 22), 16 + i // cols * (h + 22)))
    x, y = 26, out.height - 38
    for c, t in ((WEALTH[0], "бедный дом"), (WEALTH[1], "средний"), (WEALTH[2], "богатый"), (USE[1], "дом с лавкой"), (USE[2], "мастерские"), (USE[3], "склад"), (USE[4], "дом схода"), (USE[5], "святилище"), (USE[6], "причал"), (USE[7], "колодец"), ((222, 208, 172), "площадь, улица"), ((70, 58, 52), "стена")):
        dr.rectangle((x, y, x + 18, y + 18), fill=c, outline=(120, 120, 120)); dr.text((x + 25, y), t, font=font(16), fill=INK); x += 48 + dr.textlength(t, font=font(16))
    out.save(a[0])


if __name__ == "__main__": main(sys.argv[1:])
