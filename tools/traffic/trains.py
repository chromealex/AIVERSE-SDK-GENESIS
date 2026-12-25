"""Railway cars by common sizes of their classes, nobody's livery: the stripe is in the operator's colour. y = 0 is the top of the rail, z = 0 the middle
of the car, +z its front. `bogies`: distance between the two trucks, by which the layer sets a car on the curve of the line."""
import math
import numpy as np
from shape import *

# length over the couplers, width, height over the rail, floor, distance of trucks, wheel radius, wheels: base of a truck
KINDS = {
    "fast_end": dict(L=25.8, w=2.95, H=3.89, floor=.95, bogies=17.4, r=.46, base=2.5, nose=6.2, cab=1, doors=(-9.6,), pan=0),
    "fast_mid": dict(L=24.8, w=2.95, H=3.89, floor=.95, bogies=17.4, r=.43, base=2.5, doors=(-10.4, 10.4), pan=1),
    "local_end": dict(L=23.5, w=2.88, H=4.1, floor=.85, bogies=16.5, r=.43, base=2.4, nose=1.5, cab=1, doors=(-7.4, 0, 6.2), wide=1.3, pan=0),
    "local_mid": dict(L=23.0, w=2.88, H=4.1, floor=.85, bogies=16.5, r=.43, base=2.4, doors=(-7.4, 0, 7.4), wide=1.3, pan=1),
    "metro": dict(L=19.2, w=2.75, H=3.65, floor=1.0, bogies=12.6, r=.42, base=2.1, nose=.45, cab=1, doors=(-6.6, -2.2, 2.2, 6.6), wide=1.3, pan=0),
    "tram": dict(L=14.5, w=2.55, H=3.45, floor=.35, bogies=7.4, r=.31, base=1.8, nose=1.7, cab=1, doors=(-4.6, 0, 3.6), wide=1.3, pan=1, low=1),
    "loco": dict(L=18.9, w=2.98, H=4.0, floor=1.1, bogies=9.9, r=.625, base=2.9, nose=1.3, both=1, cab=2, doors=(-6.4, 6.4), pan=2, blind=1),
    "coach": dict(L=26.4, w=2.83, H=4.05, floor=1.05, bogies=19.0, r=.46, base=2.5, doors=(-12.1, 12.1), pan=0),
    "van": dict(L=15.7, w=2.9, H=4.1, floor=1.2, bogies=10.0, r=.46, base=1.85, freight="van"),
    "tank": dict(L=14.0, w=2.9, H=4.2, floor=1.2, bogies=8.6, r=.46, base=1.85, freight="tank"),
    "flat": dict(L=19.8, w=2.9, H=1.15, floor=1.15, bogies=14.2, r=.46, base=1.85, freight="flat"),
    "hopper": dict(L=14.6, w=3.0, H=3.6, floor=1.2, bogies=9.2, r=.46, base=1.85, freight="hopper"),
}
LIGHT, DARK, STEEL, BLACK, ROOF, WINDOW = (224, 226, 228), (58, 60, 64), (120, 122, 126), (20, 21, 23), (128, 131, 135), (26, 31, 37)


def half_section(d, n):
    """From the middle of the roof down the side to the floor: x, y and the way along the skin."""
    w, H, f = d["w"] / 2, d["H"], d["floor"]; rr = .62 if d.get("blind") else .78; dome = .16; k = np.linspace(0, math.pi / 2, n)
    x = [0, *(w - rr + rr * np.sin(k)), w, w - .015, w - .10, 0]; y = [H, *(H - dome - rr * .62 + rr * .62 * np.cos(k)), (H + f) / 2, f + .28, f - .12, f - .12]
    x, y = np.array(x), np.array(y); return x, y, np.r_[0, np.cumsum(np.hypot(np.diff(x), np.diff(y)))]


def skin(d, r, q):
    """The body as one tube along z. Ends of a driving car are drawn in and lowered."""
    n = (9, 5, 3, 2)[q]; x, y, way = half_section(d, n); L = d["L"] - (.5 if not d.get("freight") else .9); nose = d.get("nose", 0); m = (16, 8, 4, 2)[q]
    z = np.r_[-L / 2, np.linspace(-L / 2 + max(nose if d.get("both") else 0, .05), L / 2 - max(nose, .05), (9, 5, 3, 2)[q]), L / 2]
    if nose: t = np.linspace(0, 1, m + 1)[1:]; z = np.r_[z[z <= L / 2 - nose + 1e-6], L / 2 - nose + nose * np.sin(t * math.pi / 2)]; z = np.unique(np.r_[z, -z[z > L / 2 - nose]] if d.get("both") else z)
    p, uv = [], []; xx, yy, ww = np.r_[x, -x[-2::-1]], np.r_[y, y[-2::-1]], np.r_[way, way[-2::-1]]
    for c in z:
        k = 0. if not nose else np.clip(((abs(c) if d.get("both") else c) - (L / 2 - nose)) / nose, 0, 1); low = d["floor"] - .12
        if nose > 4: sx, sy, base = math.sqrt(max(1 - (k * .985) ** 2.4, 0)) ** .9, 1 - .80 * k ** 1.9, low + .05 * k
        elif nose > 1: sx, sy, base = 1 - .20 * k ** 2.4, 1 - .50 * k ** 2.2, low
        elif nose: sx, sy, base = 1 - .05 * k ** 2, 1 - .05 * k ** 2, low
        else: sx, sy, base = 1, 1, low
        q2 = (yy - low) * sy + base; p.append(np.stack([xx * sx, q2, np.full(len(xx), c)], -1)); uv.append(r.uv(np.full(len(xx), c + d["L"] / 2), np.minimum(ww, r.h)))
    out = [outward(grid(np.array(p), np.array(uv)))]
    for e, s in ((0, -1), (-1, 1)):         # the flat ends
        ring = np.array(p[e]); c = ring.mean(0); v = np.r_[[c], ring]; i = np.arange(1, len(ring)); f = np.c_[np.zeros(len(i), int), i, i + 1]; g = d["face"] if s > 0 or d.get("both") else d["back"]
        a = Part(v, f, g.uv(np.clip(v[:, 0] + g.w / 2, 0, g.w), np.clip(d["H"] - v[:, 1], 0, g.h)))
        if np.cross(v[f[3, 1]] - c, v[f[3, 2]] - c)[2] * s < 0: a.f = a.f[:, ::-1]
        out.append(a)
    return out


def truck(d, z, q, spot):
    r, b, m = d["r"], d["base"] / 2, (22, 12, 6)[q]; out = []; dark, steel, black = spot
    for s in (-1, 1):
        for x in (-1, 1):
            c = x * .7175; out.append(outward(lathe([(c - x * .035, .0), (c - x * .035, r * 1.06), (c - x * .005, r * 1.05), (c, r), (c + x * .10, r * .985), (c + x * .10, r * .86), (c + x * .055, r * .80), (c + x * .06, r * .25), (c + x * .11, r * .22), (c + x * .11, 0)] if q < 2 else [(c, 0), (c, r), (c + x * .1, r), (c + x * .1, 0)], m, "x", (0, r, z + s * b), spot=steel, material=METAL)))
            if q < 2: out.append(box((x * .98 - .09, r - .15, z + s * b - .17), (x * .98 + .09, r + .16, z + s * b + .17), PAINT, dark)); [out.append(tube((x * .98, r + .12, z + s * b + o), (x * .98, r + .42, z + s * b + o), .07, 8, PAINT, black)) for o in ((-.24, .24) if q == 0 else (0,))]
        out.append(tube((-.72, r, z + s * b), (.72, r, z + s * b), .085, 8 if q < 2 else 4, METAL, steel))
    for x in (-1, 1): out.append(box((x * .98 - .07, r + .06, z - b - .28), (x * .98 + .07, r + .24, z + b + .28), PAINT, dark)); out.append(box((x * .98 - .06, r - .12, z - .35), (x * .98 + .06, r + .1, z + .35), PAINT, dark))
    out.append(box((-.95, r + .02, z - .28), (.95, r + .30, z + .28), PAINT, dark)); return out


def pantograph(d, z, q, spot):
    if q > 1: return []
    y = d["H"]; out = [box((-.55, y - .02, z - .7), (.55, y + .1, z + .7), PAINT, spot)]; n = 6
    out += [tube((0, y + .1, z - .6), (0, y + .72, z + .75), .035, n, METAL, spot)]
    for s in (-1, 1): out += [tube((s * .1, y + .72, z + .75), (s * .42, y + 1.45, z - .2), .018, n, METAL, spot)]
    for o in (-.18, .18): out += [tube((-.55, y + 1.47, z - .2 + o), (.55, y + 1.47, z - .2 + o), .022, n, METAL, spot)] + [tube((s * .55, y + 1.47, z - .2 + o), (s * .82, y + 1.30, z - .2 + o), .018, n, METAL, spot) for s in (-1, 1)]
    return out


def car(name, sheet, q, regions):
    d = {**KINDS[name], **regions}; L = d["L"]; dots = regions["dots"]; dark, steel, black, light, roof = (dots.uv(.15 + .3 * k, .15) for k in range(5)); parts = []; kind = d.get("freight"); f = d["floor"]; rng = np.random.default_rng(5)
    if q < 3:
        for s in (-1, 1): parts += truck(d, s * d["bogies"] / 2, q, (dark, steel, black))
    else:
        for s in (-1, 1): parts.append(box((-1, .02, s * d["bogies"] / 2 - d["base"] * .75), (1, d["r"] * 2, s * d["bogies"] / 2 + d["base"] * .75), PAINT, black))
    if not kind:
        parts += skin(d, regions["side"], q)
        if q < 2:
            for s in (-1, 1):       # boxes under the floor, gangways, couplers, gear on the roof
                if not d.get("low"):
                    z = -d["bogies"] / 2 + d["base"] + .5
                    while z < d["bogies"] / 2 - d["base"] - 1.4: w = .9 + rng.random() * 1.3; parts.append(box((s * .55 - .5 * (s < 0) * 1.4, .38, z), (s * .55 + .5 * (s > 0) * 1.4, f - .1, min(z + w, d["bogies"] / 2 - d["base"] - .3)), PAINT, dark)); z += w + .15
                if not (d.get("nose") and s > 0) and not d.get("both") and name != "tram": parts.append(box((-.62, f - .05, s * (L / 2 - .27) - .26), (.62, f + 2.15, s * (L / 2 - .27) + .26), RUBBER, black))
                if not d.get("low"): parts.append(tube((0, .98, s * (L / 2 - .5)), (0, .98, s * (L / 2 + (-.02 if not (d.get("nose", 0) > 4 and s > 0) else -.4))), .12, 8, PAINT, dark))
                if d.get("both"):
                    for x in (-1, 1): parts += [tube((x * .875, 1.04, s * (L / 2 - .5)), (x * .875, 1.04, s * (L / 2 - .02)), .09, 8, PAINT, dark), tube((x * .875, 1.04, s * (L / 2 - .02)), (x * .875, 1.04, s * (L / 2 + .03)), .22, 14, METAL, steel)]
            if not d.get("nose", 0) > 4:
                for z in ((-.24, .2) if not d.get("both") else (-.08, .1)): parts.append(box((-.72, d["H"] - .12, L * z - 1.5), (.72, d["H"] + .16, L * z + 1.5), PAINT, roof, taper=.12))
            if d.get("pan"): parts += pantograph(d, -L * .36, q, steel) + (pantograph(d, L * .30, q, steel)[:2] if d["pan"] > 1 else [])
    else:
        h = L / 2 - .55; r = regions["side"]
        parts += [box((s * .55 - .09, f - .42, -h), (s * .55 + .09, f - .02, h), PAINT, dark) for s in (-1, 1)] + [box((-d["w"] / 2 + .1, f - .32, s * h - .12), (d["w"] / 2 - .1, f + .02, s * h + .12), PAINT, dark) for s in (-1, 1)]
        if q < 2:
            for s in (-1, 1):
                for x in (-1, 1): parts += [tube((x * .875, 1.04, s * h), (x * .875, 1.04, s * (L / 2 - .02)), .08, 8, PAINT, dark), tube((x * .875, 1.04, s * (L / 2 - .03)), (x * .875, 1.04, s * (L / 2 + .01)), .22, 12, METAL, steel)]
                parts += [box((s * 1.3 - .02, .55 + .3 * k, h - .5), (s * 1.3 + .02, .58 + .3 * k, h - .1), PAINT, steel) for k in range(3)]
            parts += [tube((-.4, .72, -1.1), (-.4, .72, .3), .17, 10, PAINT, dark), tube((.25, .8, -.6), (.25, .8, .8), .2, 10, PAINT, dark)]
        if kind == "van":
            w = d["w"] / 2; parts.append(box((-w, f, -h), (w, d["H"] - .35, h), PAINT, uv=r)); a = np.linspace(-1, 1, (11, 7, 5, 3)[q]); p = np.stack([np.stack([a * (w + .03), d["H"] - .37 + .37 * (1 - a ** 2), np.full(len(a), z)], -1) for z in np.linspace(-h - .04, h + .04, 2)]); parts.append(grid(p, spot=roof)); parts[-1].f = parts[-1].f[:, ::-1] if parts[-1].normals()[0][1] < 0 else parts[-1].f; parts[-1].n = None
            if q < 2: parts += [box((s * (w + .05) - .035, f + .1, z - .04), (s * (w + .05) + .035, d["H"] - .42, z + .04), PAINT, dots.uv(1.65, .15)) for s in (-1, 1) for z in np.linspace(-h + .1, h - .1, 11)]
        elif kind == "tank":
            R, y, t = 1.42, f + 1.52, L / 2 - 1.05; prof = [(-t, .001), (-t + .04, .5 * R), (-t + .16, .82 * R), (-t + .36, R), (0, R), (t - .36, R), (t - .16, .82 * R), (t - .04, .5 * R), (t, .001)]; parts.append(outward(lathe(prof, (40, 20, 10, 6)[q], at=(0, y, 0), uv=r)))
            if q < 2:
                parts += [tube((0, y + R - .1, 0), (0, y + R + .22, 0), .36, 16, PAINT, steel), box((-.35, y + R + .05, -2.2), (.35, y + R + .09, 2.2), PAINT, steel)] + [tube((x, y + R + .06, -2.2), (x, y + R + .06, 2.2), .02, 5, METAL, steel) for x in (-.36, .36)]
                for s in (-1, 1): parts += [box((-1.05, f, s * d["bogies"] / 2 - .2), (1.05, y - .9, s * d["bogies"] / 2 + .2), PAINT, dark)] + [tube((x, f, 1.5 * s), (x * .25, y + R + .1, 1.5 * s * .15 + .2 * s), .025, 5, METAL, steel) for x in (-1.46, 1.46)]
        elif kind == "hopper":
            w = d["w"] / 2; parts.append(box((-w, f, -h + .4), (w, d["H"], h - .4), PAINT, uv=r)); y = d["H"] + .01; t = (13, 9, 5, 3)[q]; g = np.linspace(-1, 1, t); X, Z = np.meshgrid(g * (w - .1), np.linspace(-h + .5, h - .5, t * 2 - 1)); hill = .42 * np.maximum(0, 1 - (X / w) ** 2) * (.75 + .25 * np.cos(Z * 1.6)) * np.clip((h - .4 - np.abs(Z)) * 1.2, 0, 1); p = grid(np.stack([X, y + hill, Z], -1), spot=black, material=RUBBER); p.f = p.f if p.normals()[t * t // 2][1] > 0 else p.f[:, ::-1]; p.n = None; parts.append(p)
            if q < 2: parts += [box((s * (w + .05) - .05, f - .1, z - .06), (s * (w + .05) + .05, d["H"] + .04, z + .06), PAINT, dots.uv(1.65, .15)) for s in (-1, 1) for z in np.linspace(-h + .5, h - .5, 9)]
        else:                       # containers: one long, one short or two short
            y, g = f + .04, regions["box"]; parts.append(box((-1.25, f - .06, -h), (1.25, f + .02, h), PAINT, dark))
            for z, ln, k in ((-h + .1 + 6.1, 12.19, 0), (h - .1 - 3.03, 6.06, 1)): e = box((-1.219, y, z - ln / 2), (1.219, y + 2.59, z + ln / 2), PAINT, uv=g[k]); parts.append(e)
            if q == 0:
                for z, ln in ((-h + 6.2, 12.19), (h - 3.13, 6.06)): parts += [box((sx * 1.2 - .06, y, z + sz * (ln / 2 - .05) - .06), (sx * 1.2 + .06, y + 2.6, z + sz * (ln / 2 - .05) + .06), PAINT, dots.uv(1.65, .15)) for sx in (-1, 1) for sz in (-1, 1)]
    H = d["H"] if kind != "flat" else 3.8; front = L / 2 - (.35 if not d.get("nose", 0) > 4 else 1.5); ly = f + (.35 if d.get("nose", 0) > 4 else .3)
    return parts, dict(hub=(0, 0, 0), mid=0., size=(d["w"], H, L), lights=dict(tip=(d["w"] * .33, ly, front), tail=(0, ly, -L / 2 + .2), top=(0, H, 0), belly=(0, 0, 0), beam=(d["bogies"], 1 if d.get("cab") else 0, 0, 0)))


def sheet(name):
    d = KINDS[name]; s = Sheet(2048, min(76, 2030 / d["L"])); x, y, way = half_section(d, 9); g = {}; kind = d.get("freight"); L = d["L"]; f = d["floor"]
    top = way[-1] if not kind else {"van": 2.7, "hopper": 2.6, "tank": math.pi * 1.42, "flat": .4}[kind]; r = g["side"] = s.region(L, top)
    g["face"], g["back"] = s.region(3.1, 4.3), s.region(3.1, 4.3); g["dots"] = s.region(2.1, .3, 100); at = lambda h: np.interp(-h, -y[1:-2], way[1:-2])          # height over the rail to the place on the skin
    [g["dots"].rect(.3 * i, 0, .3 * i + .3, .3, c, (k, 0, m)) for i, (c, k, m) in enumerate(((DARK, 170, 0), (STEEL, 90, 0), (BLACK, 200, 0), (LIGHT, 90, 0), (ROOF, 150, 0), ((158, 160, 162), 140, 255)))]
    if kind: return freight(kind, d, s, g, r)
    tone = LIGHT; r.fill(tone, (74, 0, 0)); eave = at(d["H"] - .55); r.rect(0, 0, L, eave, ROOF, (150, 0, 0)); fast = d.get("nose", 0) > 4 or name == "fast_mid"
    for z in np.arange(.8, L, 1.6): r.line([(z, 0), (z, eave)], (104, 107, 111), .02)
    belt = (at(f + 1.02 + (.05 if fast else 0)), at(f + 1.92)); low = at(f + .1); r.rect(0, at(f + .16), L, way[-1], (92, 95, 100), (130, 0, 0)); r.rect(0, at(f + .62), L, at(f + .24), (214, 214, 214), (74, 0, 255))
    ends = (L - max(d.get("nose", 0), .4) - (.6 if d.get("cab") else 0), max(d["nose"], .4) + .6 if d.get("both") else .8); rng = np.random.default_rng(len(name) * 7)
    if d.get("blind"):
        r.rect(0, at(d["H"] - .7), L, at(f + .16), (226, 226, 226), (70, 0, 255)); [r.rect(z, belt[1] - .1, z + 1.0, belt[1] + .45, (70, 73, 78), (160, 0, 0), .03) for z in np.arange(4.2, L - 5, 1.35)]
        for z in np.arange(4.2, L - 5, 1.35):
            for k in range(8): r.line([(z + .05, belt[1] - .06 + k * .065), (z + .95, belt[1] - .06 + k * .065)], (30, 32, 35), .018)
    else:
        if fast: r.rect(1.0, belt[1] - .06, ends[0], belt[0] + .06, (32, 35, 40), (30, 0, 0), .12)
        if name in ("local_end", "local_mid", "metro", "tram"): r.rect(.3, belt[1] - .10, ends[0], belt[0] + .08, (40, 43, 48), (40, 0, 0), .1)
        wide = d.get("wide", .9); z = ends[1]; step = 1.95 if name in ("fast_mid", "fast_end", "coach") else 1.6; ww = 1.45 if step > 1.7 else 1.25; doors = [L / 2 + q for q in d["doors"]]
        while z + ww < ends[0]:
            if all(abs(z + ww / 2 - q) > (wide + ww) / 2 + .15 for q in doors): g0 = int(200 + 45 * rng.random()); r.rect(z - .03, belt[1] - .03, z + ww + .03, belt[0] + .03, (70, 73, 78), (120, 0, 0), .09); r.rect(z, belt[1], z + ww, belt[0], WINDOW, (22, g0, 0), .08); z += step
            else: z += .12
        for q in doors:
            a, b = at(min(d["H"] - .72, f + 2.12)), at(f - .02); r.rect(q - wide / 2 - .05, a - .05, q + wide / 2 + .05, b, (48, 50, 54), (120, 0, 0), .05); r.rect(q - wide / 2, a, q + wide / 2, b, (206, 208, 210), (70, 0, 255), .04)
            for h in ((-1, 1) if wide > 1 else (0,)): c = q + h * wide / 4; hw = wide / 4 - .09 if wide > 1 else wide / 2 - .14; r.rect(c - hw, a + .16, c + hw, at(f + .85), WINDOW, (22, 225, 0), .08)
            if wide > 1: r.line([(q, a), (q, b)], (28, 30, 33), .03)
            r.disc(q + wide / 2 + .18, at(f + 1.05), .045, (190, 160, 40), (90, 160, 0))
    for z in np.arange(2.2, L, 2.4): r.line([(z, eave), (z, way[-1])], (176, 179, 183), .010)
    r.weather(len(name), .035, .05, .22); face(name, d, g["face"], True); face(name, d, g["back"], False)
    if d.get("nose", 0) > 4:            # the windscreen lies on the drawn out nose itself
        c = L - d["nose"] - .1; r.rect(c + .9, 0, c + 3.2, 1.02, (22, 26, 32), (18, 8, 0), .25); e = L - 1.6; r.poly([(e, at(f + 1.3)), (e + .75, at(f + 1.05)), (e + .7, at(f + .85)), (e, at(f + .95))], (238, 240, 242), (30, 0, 0))
    elif d.get("both"):
        for c in ((L - d["nose"] - .25, 1), (d["nose"] + .25, -1)): r.rect(min(c[0] - .75 * c[1], c[0]), belt[1], max(c[0] - .75 * c[1], c[0]), belt[0], WINDOW, (22, 12, 0), .08)
    return s, g


def face(name, d, g, front):
    H, f, w = d["H"], d["floor"], d["w"]; m = g.w / 2; y = lambda h: H - h; g.fill((224, 225, 226) if front and d.get("cab") else (96, 99, 104), (76, 0, 255 if front and d.get("cab") else 0)); drop = .50 if 1 < d.get("nose", 0) < 4 else 1; low = f - .12
    z = lambda h: y(low + (h - low) * (1 - drop if drop < 1 else 1))
    if front and d.get("cab"):
        if d.get("nose", 0) > 4: return
        if d["nose"] > 1: g.rect(m - w * .36, z(H - .5) - .02, m + w * .36, z(f + 1.0), (24, 28, 34), (18, 8, 0), .12); g.rect(0, y(f + .28), g.w, g.h, (60, 62, 66), (150, 0, 0)); [g.disc(m + s * w * .33, y(f + .42), .10, (240, 240, 236), (30, 0, 0)) for s in (-1, 1)]
        else:
            g.rect(m - w * .42, y(f + 2.15), m + w * .42, y(f + .95), (30, 34, 40), (22, 8, 0), .12); g.rect(m - .34, y(f + 2.0), m + .34, y(f - .05), (60, 63, 68), (90, 0, 0), .05); g.rect(m - .26, y(f + 1.9), m + .26, y(f + 1.05), WINDOW, (20, 10, 0), .05); [g.disc(m + s * w * .36, y(f + .45), .11, (240, 240, 236), (30, 0, 0)) for s in (-1, 1)]
            g.rect(m - .5, y(H - .25), m + .5, y(H - .48), BLACK, (40, 0, 0), .04)
    else: g.rect(m - .45, y(f + 2.05), m + .45, y(f), (50, 52, 56), (120, 0, 0), .04)
    g.weather(3, .04, .02)


def freight(kind, d, s, g, r):
    L = d["L"]; g["face"].fill(DARK); g["back"].fill(DARK); rng = np.random.default_rng(9)
    if kind == "van":
        r.fill((206, 206, 206), (150, 0, 255)); h = L - 1.1; [r.line([(z, 0), (z, r.h)], (150, 150, 150), .05) for z in np.arange(.4, h, .42)]
        for c in (h * .3, h * .7): r.rect(c - 1.3, .12, c + 1.3, r.h - .1, (190, 190, 190), (150, 0, 255)); r.frame(c - 1.3, .12, c + 1.3, r.h - .1, (96, 96, 96), .05); r.line([(c, .12), (c, r.h - .1)], (90, 90, 90), .03); [r.line([(c - 1.3 + k * .26, .16), (c - 1.3 + k * .26, r.h - .14)], (158, 158, 158), .04) for k in range(1, 10)]; r.rect(c + .5, 1.2, c + .9, 1.32, (60, 60, 60), (120, 0, 0))
        r.weather(1, .13, .06, .35)
    elif kind == "tank":
        r.fill((168, 171, 174), (110, 0, 0)); [r.line([(z, 0), (z, r.h)], (128, 131, 134), .03) for z in np.linspace(.6, L - .6, 6)]; m = L / 2; r.rect(m - .8, 0, m + .8, r.h * .8, (112, 100, 86), (190, 0, 0), .3); r.rect(m + 2, r.h * .42, m + 2.7, r.h * .42 + .3, (225, 120, 30), (110, 0, 0)); r.rect(2.2, r.h * .44, 4.2, r.h * .46, (60, 60, 60)); r.weather(2, .13, .02, .4)
    elif kind == "hopper":
        r.fill((186, 186, 186), (160, 0, 255)); h = L - 1.9; [r.frame(z, .12, z + h / 8 - .1, r.h - .12, (150, 150, 150), .05) for z in np.linspace(.05, h - h / 8, 8)]; r.weather(4, .18, .05, .4)
    else:
        r.fill(DARK); boxes = []
        for ln, tone in ((12.19, 214), (6.06, 200)):
            b = s.region(ln, 2.6); b.fill((tone,) * 3, (140, 0, 255)); [b.line([(z, .12), (z, 2.45)], (tone - 38,) * 3, .07) for z in np.arange(.16, ln, .28)]; [b.line([(z + .09, .12), (z + .09, 2.45)], (tone + 18,) * 3, .05) for z in np.arange(.16, ln, .28)]; b.rect(0, 0, ln, .12, (tone - 20,) * 3); b.rect(0, 2.45, ln, 2.6, (tone - 30,) * 3)
            b.rect(ln - 1.3, .3, ln - .25, .42, (236, 236, 236), (140, 0, 0)); b.rect(ln - .9, .5, ln - .25, .58, (236, 236, 236), (140, 0, 0)); b.weather(int(ln), .10, .04, .2); boxes.append(b)
        g["box"] = boxes
    return s, g
