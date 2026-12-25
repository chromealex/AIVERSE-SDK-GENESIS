"""Airliners by their published sizes (makers' airport planning documents): body, wing, tails, engines, wheels. Paint is nobody's: white, the fin in
the operator's colour. y = 0 is the ground under the wheels, z = 0 the middle of the length."""
import math
import numpy as np
from shape import *

# length, span, height; body width and height; middle of the body over the ground; engines: how many, place along the half span, length, diameter;
# wing: low or high, sweep of the leading edge, chords at root, kink and tip, place of the kink; seats rows of windows
KINDS = {
    "a320": dict(L=37.57, S=35.8, H=11.76, w=3.95, h=4.14, mid=3.75, engines=2, at=.32, el=4.4, ed=2.45, sweep=27, root=7.0, kink=3.75, tip=1.5, k=.37, wing=.44, tail=12.45, fin=5.9, exits=(.13, .43, .47, .84), tipfin="blend"),
    "a321": dict(L=44.51, S=35.8, H=11.76, w=3.95, h=4.14, mid=3.75, engines=2, at=.32, el=4.7, ed=2.65, sweep=27, root=7.0, kink=3.75, tip=1.5, k=.37, wing=.445, tail=12.45, fin=5.9, exits=(.11, .33, .62, .86), tipfin="blend"),
    "b738": dict(L=39.5, S=35.8, H=12.5, w=3.76, h=4.01, mid=3.45, engines=2, at=.27, el=4.3, ed=2.25, sweep=27.5, root=7.3, kink=4.1, tip=1.4, k=.33, wing=.43, tail=14.3, fin=6.6, exits=(.12, .43, .465, .85), tipfin="blend", flat=.12, dorsal=1),
    "b77w": dict(L=73.86, S=64.8, H=18.5, w=6.2, h=6.2, mid=5.5, engines=2, at=.30, el=7.3, ed=3.95, sweep=34, root=13.6, kink=8.0, tip=2.0, k=.32, wing=.42, tail=21.5, fin=9.2, exits=(.09, .24, .44, .62, .86), tipfin="rake", wheels=6),
    "b789": dict(L=62.8, S=60.1, H=17.0, w=5.77, h=5.94, mid=5.15, engines=2, at=.325, el=6.2, ed=3.55, sweep=34.5, root=12.0, kink=6.7, tip=1.6, k=.34, wing=.42, tail=19.8, fin=8.6, exits=(.095, .27, .57, .84), tipfin="rake"),
    "a333": dict(L=63.66, S=60.3, H=16.8, w=5.64, h=5.64, mid=5.2, engines=2, at=.31, el=6.4, ed=3.1, sweep=32, root=11.6, kink=6.9, tip=2.3, k=.33, wing=.43, tail=19.4, fin=8.3, exits=(.09, .29, .62, .86), tipfin="blend"),
    "a359": dict(L=66.8, S=64.75, H=17.05, w=5.96, h=6.09, mid=5.3, engines=2, at=.32, el=6.5, ed=3.5, sweep=34, root=13.0, kink=7.2, tip=1.8, k=.33, wing=.43, tail=19.2, fin=8.5, exits=(.09, .29, .60, .85), tipfin="blend"),
    "a388": dict(L=72.72, S=79.75, H=24.1, w=7.14, h=8.41, mid=6.6, engines=4, at=.37, at2=.65, el=6.2, ed=3.5, sweep=36, root=17.8, kink=10.4, tip=3.0, k=.36, wing=.42, tail=30.4, fin=13.5, exits=(.10, .27, .47, .62, .82), decks=2, tipfin="fence", wheels=6),
    "b744": dict(L=70.66, S=64.4, H=19.4, w=6.5, h=7.0, mid=5.5, engines=4, at=.36, at2=.66, el=5.6, ed=2.9, sweep=40, root=14.8, kink=9.3, tip=3.0, k=.38, wing=.41, tail=22.2, fin=9.9, exits=(.09, .24, .42, .60, .84), hump=1.05, tipfin="blend"),
    "e190": dict(L=36.24, S=28.72, H=10.57, w=3.01, h=3.35, mid=3.0, engines=2, at=.31, el=3.6, ed=1.95, sweep=27, root=5.6, kink=3.3, tip=1.3, k=.36, wing=.46, tail=12.1, fin=5.5, exits=(.12, .47, .85), tipfin="blend"),
    "crj9": dict(L=36.4, S=24.85, H=7.5, w=2.69, h=2.69, mid=2.3, engines=2, rear=1, el=3.9, ed=1.5, sweep=28, root=5.3, kink=3.3, tip=1.2, k=.36, wing=.55, tail=8.5, fin=3.7, exits=(.12, .47, .5), tee=1, tipfin="blend"),
    "at76": dict(L=27.17, S=27.05, H=7.65, w=2.87, h=2.87, mid=2.15, engines=2, at=.30, el=4.6, ed=1.35, sweep=3, root=2.6, kink=2.6, tip=1.6, k=.36, wing=.43, tail=7.3, fin=4.3, exits=(.13, .80), tee=1, high=1, prop=1.97, blades=6),
}
WHITE, GREY, DARK, STEEL, BLACK = (232, 234, 236), (168, 172, 177), (62, 64, 68), (150, 152, 156), (17, 18, 20)
SEAM = (150, 153, 157)
NOSE, TAIL = 1.55, 3.1              # lengths of the rounded ends in heights of the body


def outline(d, s):
    """Half width, half height and rise of the middle at s metres from the nose."""
    a, b = d["w"] / 2, d["h"] / 2; ln, lt = NOSE * d["h"], TAIL * d["h"] * (1.12 if d["L"] > 60 else 1); s = np.asarray(s, float)
    t = np.clip(s / ln, 0, 1); k = np.clip(1 - (1 - t) ** 2.0, 0, 1) ** .60; rise = -.30 * b * (1 - t) ** 2.2
    u = np.clip((s - (d["L"] - lt)) / lt, 0, 1); q = 1 - .93 * u ** 1.75
    w, h = a * k * q, b * k * (1 - .91 * u ** 1.6); rise = rise + (b - h) * .72 * (u > 0) * np.minimum(1, u * 4)
    if d.get("hump"):               # the upper deck of the 747
        m = np.interp(s, (0, 2, 7, 17, 25, 99), (0, .3, 1, 1, 0, 0)) * d["hump"]; h = h + m * .5; rise = rise + m * .5
    return w, h, rise


def body(d, sheet, q, regions):
    n, L = (56, 28, 14, 8)[q], d["L"]; strips = regions["body"]; cut = L / len(strips); half = math.pi / 4 * (d["w"] + d["h"])
    ln, lt = NOSE * d["h"], TAIL * d["h"]; m = (22, 11, 5, 3)[q]
    s = np.r_[ln * np.linspace(0, 1, m) ** 2, np.linspace(ln, L - lt, (14, 6, 3, 2)[q]), L - lt + lt * np.linspace(0, 1, (16, 8, 4, 3)[q])]
    if d.get("hump") and q < 3: s = np.r_[s, np.linspace(ln, 27, (18, 8, 4)[q])]
    out = []; a = np.linspace(0, TAU, n + 1); fold = np.abs((np.linspace(0, 2, n + 1) + 1) % 2 - 1)
    for i, r in enumerate(strips):
        z = np.unique(np.round(np.r_[s[(s > i * cut) & (s < i * cut + cut)], i * cut, i * cut + cut], 4)); w, h, rise = outline(d, z)
        p = np.stack([w[:, None] * np.sin(a), d["mid"] + rise[:, None] + h[:, None] * np.cos(a), np.repeat(L / 2 - z[:, None], n + 1, 1)], -1)
        out.append(grid(p, r.uv(np.repeat(z[:, None] - i * cut, n + 1, 1), np.repeat(fold[None] * half, len(z), 0)), flip=True))
    whole = Part(np.concatenate([p.v for p in out]), np.concatenate([p.f + k for p, k in zip(out, np.cumsum([0] + [len(p.v) for p in out]))]), np.concatenate([p.uv for p in out]))
    return whole


def paint_body(d, strips):
    L, half = d["L"], math.pi / 4 * (d["w"] + d["h"]); cut = L / len(strips); v = lambda f: f * half; big = d["w"] > 4.5
    for i, r in enumerate(strips):
        r.fill(WHITE, (72, 0, 0)); r.rect(0, v(.80), r.w, half, (196, 199, 203), (90, 0, 0))
        for k in range(int(L / 2.4) + 1): r.line([(k * 2.4 - i * cut, 0), (k * 2.4 - i * cut, half)], SEAM, .010)
        for f in (.10, .27, .56, .69, .80, .92): r.line([(0, v(f)), (r.w, v(f))], SEAM, .009)
        r.weather(i, .018, .03, .10)
        def each(s0, s1):       # the part of a stretch of the whole body that lies on this strip
            return s0 - i * cut, s1 - i * cut
        rows = [(.355, NOSE * d["h"] * .95, L - TAIL * d["h"] * .72)] if d.get("decks") != 2 else [(.262, NOSE * d["h"] * 1.0, L - TAIL * d["h"] * .72), (.475, NOSE * d["h"] * .8, L - TAIL * d["h"] * .7)]
        if d.get("hump"): rows = [(.43, NOSE * d["h"] * .8, L - TAIL * d["h"] * .72), (.235, 8, 21)]
        ww, wh, step = (.27, .40, .55) if big else (.24, .35, .53)
        if d["L"] > 62 and d["w"] < 6: ww, wh = .30, .47
        exits = [L * e for e in d["exits"]]; rng = np.random.default_rng(int(L * 10))
        for f, a, b in rows:
            lit = .8
            for k in range(int((b - a) / step)):
                s = a + k * step; x, _ = each(s, s)
                if any(abs(s - e) < .72 for e in exits) or x < -.4 or x > r.w + .4: continue
                y = v(f); r.rect(x - ww / 2 - .045, y - wh / 2 - .045, x + ww / 2 + .045, y + wh / 2 + .045, (205, 208, 211), (80, 0, 0), ww / 2); g = int(150 + 90 * rng.random()) if rng.random() < lit else 26
                r.rect(x - ww / 2, y - wh / 2, x + ww / 2, y + wh / 2, (34, 39, 46), (26, g, 0), ww / 2)
            if f == rows[0][0] or d.get("decks") == 2:
                for e in exits:
                    small = not big and .25 < e / L < .7; w, up, dn = (.27, .62, .35) if small else (.45 if not big else .55, .85 if not big else .95, .98 if not big else 1.05); x, _ = each(e, e); y = v(f)
                    r.frame(x - w - .07, y - up - .07, x + w + .07, y + dn + .07, (120, 126, 134), .035, .16); r.frame(x - w, y - up, x + w, y + dn, (92, 96, 102), .016, .14)
                    r.rect(x - .1, y - .32, x + .1, y - .02, (30, 34, 40), (30, 60, 0), .07); r.rect(x - .16, y + .22, x + .16, y + .29, STEEL, (60, 0, 0), .02)
        if i == 0:
            k = d["h"] / 4.1; g = (24, 28, 34); shine = (18, 8, 0)
            for pts in ([(1.42, .02), (2.02, .02), (2.32, .80), (1.72, .98)], [(1.80, 1.05), (2.38, .87), (2.86, 1.50), (2.25, 1.68)], [(2.36, 1.73), (2.93, 1.56), (3.20, 1.83), (2.80, 1.92)]):
                p = [(s * k, t * k * (.94 if not d.get("hump") else .7)) for s, t in pts]; c = np.mean(p, 0); r.poly([tuple(c + (np.array(q) - c) * 1.10) for q in p], (92, 96, 102), (90, 0, 0)); r.poly(p, g, shine)
            r.line([(1.0 * k, 0), (1.0 * k, half)], (120, 124, 130), .02); r.disc(.9 * k + 1.7, v(.60), .07, STEEL, (60, 0, 0)); r.disc(.9 * k + 1.9, v(.66), .05, STEEL, (60, 0, 0))
        a, b = each(L * .43, L * .60); r.rect(a, v(.90), b, half, (150, 153, 158), (110, 0, 0))
        a, b = each(L - TAIL * d["h"] * .78, L); r.poly([(a, 0), (b, 0), (b, half), (a + (b - a) * .62, half)], WHITE, (72, 0, 255)); a, b = each(L - .9, L); r.rect(a, 0, b, half, (96, 96, 98), (120, 0, 0))


def airfoil(n):
    """Upper then lower side from the front edge back, thickness 1, chord 1."""
    x = (1 - np.cos(np.linspace(0, math.pi, n))) / 2; t = 5 * (.2969 * np.sqrt(x) - .126 * x - .3516 * x ** 2 + .2843 * x ** 3 - .1036 * x ** 4); return x, t


def surface(sections, n, top, bottom, upright=False):
    """sections: (across, height, front z, chord, thickness, twist)."""
    x, t = airfoil(n); sec = np.asarray(sections, float); u = np.r_[0, np.cumsum(np.hypot(np.diff(sec[:, 0]), np.diff(sec[:, 1])))]; out = []
    for side, r in ((1, top), (-1, bottom)):
        rows, uv = [], []
        for (a, y, z, c, th, tw), k in zip(sec, u):
            lift = side * t * th * c + .02 * c * np.sin(math.pi * x); back = x * c
            rows.append(np.stack([np.full(n, a), y + lift - np.sin(tw) * back, z - np.cos(tw) * back], -1)); uv.append(r.uv(np.full(n, min(k, r.w)), np.minimum(back, r.h)))
        p = np.asarray(rows)
        if upright: p = p[..., [1, 0, 2]] * (1, 1, 1)
        g = grid(p, uv); out.append(g)
    v = np.concatenate([p.v for p in out]); f = np.concatenate([out[0].f, out[1].f[:, ::-1] + len(out[0].v)]); w = Part(v, f, np.concatenate([p.uv for p in out]))
    tip = np.r_[np.arange(len(sec) - 1, len(sec)) * n]      # the open end is closed by a fan
    a = np.arange(n) + (len(sec) - 1) * n; b = a + len(out[0].v); w.f = np.r_[w.f, np.c_[a[:-1], a[1:], b[:-1]], np.c_[a[1:], b[1:], b[:-1]]]
    c = w.v.mean(0); x0, x1, x2 = (w.v[w.f[:len(out[0].f), k]] for k in range(3)); m = np.cross(x1 - x0, x2 - x0).sum(0)
    if m[0 if upright else 1] < 0: w.f = w.f[:, ::-1]
    return w


def paint_wing(r, sec, upper, seed):
    sec = np.asarray(sec, float); u = np.r_[0, np.cumsum(np.hypot(np.diff(sec[:, 0]), np.diff(sec[:, 1])))]; c = lambda x: np.interp(x, u, sec[:, 3]); span = u[-1]
    r.fill((176, 180, 185) if upper else (188, 191, 195), (92, 0, 0)); edge = [(x, 0) for x in u]; r.poly(edge + [(x, c(x) * .055) for x in u[::-1]], (198, 201, 205), (44, 0, 0))
    q = lambda f, a=0, b=1: [(x, c(x) * f) for x in np.linspace(a * span, b * span, 12)]
    for f in (.055, .16, .30, .45, .58): r.line(q(f), (140, 144, 149), .010)
    for x in np.arange(1.1, span, 1.3): r.line([(x, c(x) * .06), (x, c(x) * .7)], (150, 154, 158), .009)
    if upper:
        for x in np.linspace(.14, .68, 8): r.frame(x * span, c(x * span) * .60, (x + .06) * span, c(x * span) * .73, (112, 116, 121), .02)
    for a, b, f in ((.06, .36, .74), (.375, .70, .73), (.72, .93, .74)):
        p = q(f, a, b); r.line(p, (84, 88, 93), .030); r.line([p[0], (p[0][0], c(p[0][0]))], (84, 88, 93), .025); r.line([p[-1], (p[-1][0], c(p[-1][0]))], (84, 88, 93), .025)
    r.weather(seed, .035, .0, 0)


def plane(name, sheet, q, regions):
    d = KINDS[name]; L, S = d["L"], d["S"] / 2; parts = [body(d, sheet, q, regions)]; n = (22, 12, 6, 4)[q]; sweep = math.tan(math.radians(d["sweep"])); by = d["mid"]; r = d["w"] / 2
    y0 = by + (d["h"] * .50 if d.get("high") else -d["h"] * .30); z0 = L / 2 - L * d["wing"] + d["root"] * .5; dih = math.tan(math.radians(0 if d.get("high") else 5.5)); stub = 0 if d.get("high") else r * .55
    sec = []
    for f in sorted({0, .08, d["k"], .55, .75, .9, 1.} if q < 2 else {0, d["k"], 1.}):
        x = stub + (S - stub) * f; c = np.interp(f, (0, d["k"], 1), (d["root"], d["kink"], d["tip"])); sec.append((x, y0 + dih * (x - stub) + (.018 * S * f ** 3), z0 - sweep * (x - stub), c, np.interp(f, (0, .4, 1), (.145, .115, .10)), math.radians(np.interp(f, (0, 1), (2.5, -1.0)))))
    tip = sec[-1]; kind = d.get("tipfin")
    if kind == "blend":         # a fin that grows out of the tip
        h = d["S"] * .066; x, y, z, c = tip[:4]; more = [(x + .30 * h * math.sin(a), y + .30 * h * (1 - math.cos(a)), z - .25 * h * a, c * (1 - .18 * a), .085, 0) for a in np.linspace(.4, 1.35, (4, 2, 1, 1)[q])]; e = more[-1]; more.append((e[0] + .17 * h, y + h, z - h * .95, c * .36, .07, 0))
    elif kind == "rake": x, y, z, c = tip[:4]; more = [(x + .5, y + .06, z - .75, c * .72, .09, 0), (x + 1.0, y + .14, z - 1.7, c * .30, .08, 0)]; sec = [(a - 1.0 * (a - stub) / (S - stub), *b) for a, *b in sec]; more = [(a - 1.0, *b) for a, *b in more]
    elif kind == "fence": x, y, z, c = tip[:4]; more = [(x + .02, y, z - .2, c * .8, .07, 0)]
    else: more = []
    sec += more; regions["sec"] = sec
    wing = surface(sec, n, regions["top"], regions["low"]); parts += [wing, wing.mirror()]
    if kind == "fence" and q < 2:
        f = surface([(-1.2, 0, 0, .5, .08, 0), (0, 0, .55, 1.9, .08, 0), (1.2, 0, -.6, .6, .08, 0)], n, regions["fin"], regions["fin"], True).moved((0, 0, 0)); f = Part(np.c_[f.v[:, 0] + S, f.v[:, 1] + tip[1], f.v[:, 2] + tip[2] - .4], f.f, f.uv); parts += [f, f.mirror()]
    # The belly between the wings, and the rails of the flaps under them
    grey, dark, steel, tyre, white = (regions["dots"].uv(.15 + .3 * k, .15) for k in range(5))
    if q < 3 and not d.get("high"):
        t = np.linspace(-1, 1, (15, 9, 5)[q]); a = np.linspace(0, TAU, (25, 13, 9)[q]); w = np.sqrt(np.clip(1 - np.abs(t) ** 2.6, 0, 1)); ln = d["root"] * .92
        p = np.stack([w[:, None] * d["w"] * .47 * np.sin(a), by - d["h"] * .32 + w[:, None] * d["h"] * .235 * np.cos(a), (z0 - d["root"] * .52 - t * ln)[:, None] + 0 * a], -1); parts.append(outward(grid(p, spot=grey)))
    if q < 2 and d["L"] > 20:
        for f in ((.17, .42, .56, .70) if S > 14 else (.3, .5)) if not d.get("high") else ():
            x = stub + (S - stub) * f; i = [np.interp(x, [s[0] for s in sec], [s[k] for s in sec]) for k in range(4)]; c = i[3]; ln = c * .62 + .6; t = np.linspace(-1, 1, (9, 5)[q]); a = np.linspace(0, TAU, (11, 7)[q]); w = np.sqrt(1 - np.abs(t) ** 2.2); g = .11 + d["root"] * .012
            p = np.stack([x + w[:, None] * g * np.sin(a), i[1] - .07 * c - g * .4 + w[:, None] * g * 1.5 * np.cos(a) - .05 * (t[:, None] + 1), (i[2] - c * .74 - t * ln / 2)[:, None] + 0 * a], -1); e = outward(grid(p, spot=grey)); parts += [e, e.mirror()]
    # Tails
    fh, root = d["fin"], d["fin"] * (.98 if not d.get("tee") else .85); base = by + d["h"] * .40; zf = -L / 2 + root * 1.30 + (.0 if not d.get("tee") else .3)
    fs = [(base - .2, 0, zf + .25, root * 1.08, .10, 0), (base + fh * .12, 0, zf - fh * .09, root * .96, .10, 0), (base + fh * .55, 0, zf - fh * .47, root * .68, .095, 0), (base + fh, 0, zf - fh * .86, root * .40, .09, 0)]
    if d.get("tee"): fs = [(base - .2, 0, zf, root * 1.05, .12, 0), (base + fh * .5, 0, zf - fh * .30, root * .90, .12, 0), (base + fh, 0, zf - fh * .58, root * .74, .12, 0)]
    parts.append(surface(fs, n, regions["fin"], regions["fin"], True)); regions["fs"] = fs
    if d.get("dorsal") and q < 3: parts.append(surface([(base - .15, 0, zf + 3.4, 5.4, .05, 0), (base + .75, 0, zf + 1.0, 2.6, .05, 0), (base + 1.5, 0, zf - 1.0, .6, .05, 0)], n, regions["fin"], regions["fin"], True))
    ts = d["tail"] / 2; tr = ts * (.62 if ts > 5 else .55); ty = base + fh - .05 if d.get("tee") else by + d["h"] * .24; tz = fs[-1][2] - .1 if d.get("tee") else -L / 2 + tr * 1.55; hs = math.tan(math.radians(33 if not d.get("high") else 8))
    tsec = [(.05, ty, tz, tr, .10, 0), (ts * .5, ty + ts * (.0 if d.get("tee") else .05), tz - ts * .5 * hs, tr * .70, .10, 0), (ts, ty + ts * (.0 if d.get("tee") else .10), tz - ts * hs, tr * .40, .09, 0)]; regions["ts"] = tsec
    t = surface(tsec, n, regions["tail"], regions["tail"]); parts += [t, t.mirror()]
    # Engines
    hubs = []; m = (36, 18, 10, 6)[q]; ed, el = d["ed"] / 2, d["el"]
    for f in [d.get("at"), d.get("at2")][:d["engines"] // 2]:
        if d.get("rear"): x, y, z = r + ed * .95, by + .55, -L / 2 + L * .235 + el / 2; i = None
        else:
            x = S * f; i = [np.interp(x, [s[0] for s in sec], [s[k] for s in sec]) for k in range(4)]; y = i[1] - ed * (1.02 if d["w"] > 4.5 else .93) - .15; z = i[2] + el * .62
            y = max(y, ed + .48)
        if d.get("prop"):
            y = y0 - .12; z = z0 + 1.75; e = outward(grid(np.stack([x + (w := np.interp(tt := np.linspace(0, 1, (12, 8, 5, 3)[q]), (0, .1, .3, .7, 1), (.35, .8, 1, .85, .2)))[:, None] * ed * .82 * np.sin(aa := np.linspace(0, TAU, m // 2 * 2 + 1)), y + w[:, None] * ed * np.cos(aa) - .15, (z - tt * 5.4)[:, None] + 0 * aa], -1), spot=white)); parts += [e, e.mirror()]
            sp = lathe([(z + .75, .001), (z + .62, .16), (z + .3, .28), (z - .02, .31)], max(8, m // 2), at=(x, y, 0), spot=dark); sp = outward(sp); parts += [sp, sp.mirror()]; hubs.append((x, y, z + .3))
            for k in range(d["blades"]):
                a = TAU * k / d["blades"]; rr = np.linspace(.2, d["prop"], (7, 4, 3, 2)[q]); w = np.interp(rr / d["prop"], (0, .25, .7, 1), (.08, .13, .16, .08)); tw = np.interp(rr / d["prop"], (0, 1), (1.1, .35)); rows = []
                for g, ww, tt in zip(rr, w, tw): rows.append([(x + g * math.sin(a) + e2 * ww * math.cos(tt) * math.cos(a), y + g * math.cos(a) - e2 * ww * math.cos(tt) * math.sin(a), z + .3 + e2 * ww * math.sin(tt)) for e2 in (-1, 1)])
                b = grid(rows, spot=dark, material=BLADE); b = Part(np.r_[b.v, b.v], np.r_[b.f, b.f[:, ::-1] + len(b.v)], np.r_[b.uv, b.uv], BLADE); parts += [b, b.mirror()]
            continue
        g = regions["pod"]; prof = [(-.00, .82), (-.03, .90), (-.10, .955), (-.3, .99), (.0 - el * .28, 1.0), (-el * .5, .97), (-el * .75, .84), (-el, .66)]
        if q > 1: prof = [prof[k] for k in (0, 3, 5, 7)]
        pod = lathe([(z + a, b * ed) for a, b in prof], m, at=(x, y, 0), uv=g); parts += [outward(pod)]
        inn = lathe([(z, .82 * ed), (z - .06, .78 * ed), (z - .35 * ed, .77 * ed), (z - .75 * ed, .80 * ed)], m, at=(x, y, 0), spot=steel, material=METAL) if q < 3 else None
        fan = regions["fan"]; a = np.linspace(0, TAU, m + 1); fz = z - (.75 * ed if q < 3 else .02); ring = np.stack([np.stack([x + k * ed * np.sin(a), y + k * ed * np.cos(a), fz + 0 * a], -1) for k in (0, .805)]); fuv = np.stack([fan.uv(.5 + .48 * k * np.sin(a), .5 - .48 * k * np.cos(a)) for k in (0, 1)]); face = grid(ring, fuv)
        if face.normals()[-1][2] < 0: face.f = face.f[:, ::-1]; face.n = None
        exh = lathe([(z - el + .02, .64 * ed), (z - el * .93, .55 * ed), (z - el * 1.10, .42 * ed), (z - el * 1.12, .30 * ed), (z - el * 1.30, .02)] if q < 3 else [(z - el, .66 * ed), (z - el * 1.2, .02)], m, at=(x, y, 0), spot=dark, material=METAL)
        eng = [outward(pod), face, outward(exh)]
        if inn is not None:
            c = inn.v[inn.f[0]]; k = np.cross(c[1] - c[0], c[2] - c[0]); o = np.array([x, y, 0]) - c.mean(0); o[2] = 0
            if np.dot(k, o) < 0: inn.f = inn.f[:, ::-1]
            eng.append(inn); eng.append(outward(lathe([(fz + .30 * ed, .002), (fz + .2 * ed, .10 * ed), (fz, .2 * ed)], max(8, m // 2), at=(x, y, 0), spot=steel)))
        if not d.get("rear") and q < 3:
            yt = i[1] + .02 * i[3]; w = .14 + .04 * ed
            pyl = np.array([[(x - w * k, y + ed * .8, z - el * .22), (x - w * k, y + ed * 1.10, z - el * .30), (x - w * k, yt, i[2] - .15)] if False else [(x + w * k * .2, y + ed * .92, z - el * .16), (x + w * k, y + ed * .86, z - el * .55), (x + w * k, y + ed * .55, z - el * 1.02), (x + w * k * .2, i[1] - .1 * i[3], i[2] - i[3] * .62)] for k in (-1, 1)])
            top = np.array([[(x + w * k * .2, y + ed * 1.0, z - el * .16), (x + w * k, max(yt, y + ed * 1.08), i[2] + .15), (x + w * k, yt, i[2] - .25 * i[3]), (x + w * k * .2, yt - .06 * i[3], i[2] - i[3] * .62)] for k in (-1, 1)])
            for k in (0, 1): eng.append(grid(np.stack([pyl[k], top[k]]), spot=grey, flip=k == 0))
            eng.append(grid(np.stack([top[0], top[1]]), spot=grey))
        if d.get("rear") and q < 3: eng.append(box((r * .8, y - .12, z - el * .72), (x - ed * .7, y + .16, z - el * .22), PAINT, grey))
        parts += eng[1:] + [e.mirror() for e in eng]
    # Wheels: gone in flight
    if q < 3:
        big = d["w"] > 4.5; wr = .68 if d["w"] > 5 else .56 if d["w"] > 3.5 else .45; ax = d.get("wheels", 4 if big else 2) // 2; track = {"b744": 5.5, "a388": 6.2}.get(name, d["w"] * (.96 if not d.get("high") else .72)); legs = []; mm = (20, 10, 6)[q]
        def wheel(x, y, z, rr, w): return [outward(lathe([(x - w / 2, rr * .55), (x - w / 2, rr * .88), (x - w * .3, rr), (x + w * .3, rr), (x + w / 2, rr * .88), (x + w / 2, rr * .55)], mm, "x", (0, y, z), spot=tyre, material=GEAR_RUBBER)), tube((x - w * .42, y, z), (x + w * .42, y, z), rr * .56, mm, GEAR, steel)]
        zm = -L * .035 if not d.get("rear") else z0 - d["root"] * .7
        if big: zm = z0 - d["root"] * .62
        for zz in np.linspace(-(ax - 1) * wr * 1.18, (ax - 1) * wr * 1.18, ax):
            for s in (-1, 1): legs += wheel(track + s * wr * .72 - wr * .2, wr, zm + zz, wr, wr * .72)
        legs.append(tube((track - wr * .2, wr, zm), (track - wr * .2 - .1, y0 + (.2 if not d.get("high") else -d["h"] * .72), zm), .15 if not big else .24, mm, GEAR, steel)); legs.append(tube((track - wr * .25, wr * 2.1, zm), (track * .55, y0 if not d.get("high") else by - d["h"] * .35, zm + .3), .07, 6, GEAR, steel))
        if ax > 1: legs.append(box((track - wr * .2 - .12, wr - .12, zm - ax * wr), (track - wr * .2 + .12, wr + .14, zm + ax * wr), GEAR, steel))
        nz = L / 2 - (L * .135 if L < 50 else L * .095); nr = wr * .78; nose = []
        for s in (-1, 1): nose += wheel(s * nr * .55, nr, nz, nr, nr * .6)
        nose += [tube((0, nr, nz), (0, by - d["h"] * .35, nz + .1), .11, mm, GEAR, steel), tube((0, nr * 2, nz), (0, by - d["h"] * .38, nz - 1.1), .05, 6, GEAR, steel)]
        if q < 2: nose += [box((s * .42 - .02, by - d["h"] * .62, nz - .9), (s * .42 + .02, by - d["h"] * .42, nz + .9), GEAR, white) for s in (-1, 1)]
        parts += legs + [e.mirror() for e in legs] + nose
        if name in ("a388", "b744"):
            inner = []
            for zz in (-1, 0, 1) if name == "a388" else (-.6, .6):
                for s in (-1, 1): inner += wheel(track * .42 + s * wr * .72, wr, zm - 3.3 + zz * wr * 2.2, wr, wr * .72)
            inner.append(tube((track * .42, wr, zm - 3.3), (track * .42, by - d["h"] * .3, zm - 3.3), .24, mm, GEAR, steel)); parts += inner + [e.mirror() for e in inner]
    e = sec[-1]; wingtip = (S - .15, tip[1] + .05, tip[2] - .1)
    lights = dict(tip=wingtip, tail=(0, by + d["h"] * .32, -L / 2 + .1), top=(0, by + d["h"] * .52 + d.get("hump", 0) * 0, L * .05), belly=(0, by - d["h"] * .56, 0), beam=(0 if not big_wing(d) else 0, by - d["h"] * .3, z0 + .2, stub + .6))
    return parts, dict(hub=hubs[0] if hubs else (0, 0, 0), lights=lights, mid=by, size=(d["S"], d["H"], L))


def big_wing(d): return d["w"] > 4.5


def sheet(name):
    """Regions first, then paint: the wing's needs its sections, which plane() works out."""
    d = KINDS[name]; big = d["L"] > 50; density = 48 if d["L"] > 60 else 74 if d["L"] > 35 else 84; half = math.pi / 4 * (d["w"] + d["h"]); span = d["S"] / 2 * 1.13 + 1
    while True:         # as fine as the sheet allows
        s, g, wd = Sheet(2048, density), {}, density * .61; count = max(1, math.ceil(d["L"] * density / 2030))
        try:
            g["body"] = [s.region(d["L"] / count, half) for _ in range(count)]
            g["top"], g["low"] = s.region(span, d["root"] * 1.02, wd), s.region(span, d["root"] * 1.02, wd)
            g["fin"] = s.region(d["fin"] * 1.55, d["fin"] * 1.35, wd); g["tail"] = s.region(d["tail"] / 2 * 1.25, d["tail"] / 2 * .7, wd); g["pod"] = s.region(d["el"] * 1.12, d["ed"] * math.pi / 2, wd); g["fan"] = s.region(1, 1, 250); g["dots"] = s.region(1.6, .3, 100); break
        except ValueError: density *= .95
    plane(name, s, 1, g); paint_body(d, g["body"]); paint_wing(g["top"], g["sec"], True, 7); paint_wing(g["low"], g["sec"], False, 8)
    f = g["fin"]; f.fill(WHITE, (70, 0, 255)); fs = np.asarray(g["fs"]); u = np.r_[0, np.cumsum(np.diff(fs[:, 0]))]; c = lambda x: np.interp(x, u, fs[:, 3]); line = [(x, c(x) * .70) for x in np.linspace(u[1] * .5, u[-1], 8)]; f.line(line, (110, 114, 119), .03); f.poly([(x, 0) for x in u] + [(x, c(x) * .05) for x in u[::-1]], (200, 203, 207), (44, 0, 0))
    for x in np.linspace(u[1], u[-1], 5): f.line([(x, c(x) * .06), (x, c(x))], (170, 173, 178), .012)
    f.weather(3, .02, .02); t = g["tail"]; t.fill((204, 207, 211), (80, 0, 0)); ts = np.asarray(g["ts"]); c = lambda x: np.interp(x, ts[:, 0], ts[:, 3]); t.line([(x, c(x) * .7) for x in np.linspace(.4, ts[-1, 0], 8)], (96, 100, 105), .03); t.poly([(x, 0) for x in ts[:, 0]] + [(x, c(x) * .05) for x in ts[::-1, 0]], (200, 203, 207), (44, 0, 0)); t.weather(4, .03, .02)
    p = g["pod"]; p.fill(WHITE, (62, 0, 0)); p.rect(0, 0, d["el"] * .085, p.h, (190, 192, 195), (34, 0, 0)); p.line([(p.w * .42, 0), (p.w * .42, p.h)], (120, 124, 129), .02); p.line([(p.w * .70, 0), (p.w * .70, p.h)], (120, 124, 129), .025); p.rect(p.w * .90, 0, p.w, p.h, (128, 128, 130), (90, 0, 0)); p.weather(5, .02, .03, .06)
    a = g["fan"]; a.fill((20, 21, 23), (120, 0, 0)); blades = 22
    for k in range(blades):
        w = TAU / blades; b = k * w; a.poly([(.5 + r * math.sin(b + r * 1.1 + o * w), .5 + r * math.cos(b + r * 1.1 + o * w)) for r, o in ((.09, 0), (.3, 0), (.485, 0), (.485, .52), (.3, .52), (.09, .5))], (74, 77, 82), (70, 0, 0)); a.line([(.5 + r * math.sin(b + r * 1.1), .5 + r * math.cos(b + r * 1.1)) for r in (.09, .2, .3, .4, .485)], (150, 154, 160), .006)
    k = g["dots"]; [k.rect(.3 * i, 0, .3 * i + .3, .3, c, (r, 0, 0)) for i, (c, r) in enumerate(((GREY, 95), (DARK, 110), (STEEL, 80), (BLACK, 215), (WHITE, 72)))]
    return s, g
