"""Mends the maps of globes.py where a spacecraft saw a body only from afar, or not at all.

Mosaics of a flyby are sharp on one side; the other one is a small picture enlarged and sharpened, all rings and
streaks. sharpness() finds such places by what they lack: contrast at the size of a pixel. mend() keeps of them only what
is wider than their own blur, the light and dark countries, and draws the rest: craters, folds and patches with the
contrast that the well-seen side of the same body has. Ground nobody saw continues its surroundings first.
Everything drawn stands on noise in space, so there is no seam at the date line and no knot at a pole.
"""
import concurrent.futures as pool
import numpy as np
from scipy.ndimage import gaussian_filter, label, map_coordinates

F = np.float32
WORKERS = pool.ThreadPoolExecutor(4)


def smooth(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)


def over_poles(v, n):
    """n rows more at the top and the bottom: beyond a pole lies the other half of the parallel."""
    half = v.shape[1] // 2
    return np.concatenate([np.roll(v[:n][::-1], half, 1), v, np.roll(v[-n:][::-1], half, 1)])


def blur(v, s):
    """Gaussian blur over the globe, s pixels of the equator wide, as wide in kilometres everywhere."""
    h, w = v.shape; k = max(1, int(s / 3)); k = 1 << int(np.log2(k))                                          # wide blurs on a smaller map
    if k > 1: v = v.reshape(h // k, k, w // k, k).mean((1, 3))
    H, W = v.shape; q = s / k; n = min(int(q * 4) + 2, H)
    lat = np.cos((np.arange(-n, H + n) + .5) / H * np.pi - np.pi / 2); wide = q / np.maximum(np.abs(lat), 1.5 / H)
    f = np.fft.rfft(over_poles(v, n), axis=1); f *= np.exp(-2 * (np.pi * np.arange(f.shape[1]) / W * wide[:, None]) ** 2); v = np.fft.irfft(f, W, axis=1)
    v = gaussian_filter(v, (q, 0), mode="nearest")[n:-n]
    if k > 1:
        y = (np.arange(h) + .5) / k - .5 + 2; x = (np.arange(w) + .5) / k - .5 + 2; p = np.pad(over_poles(v, 2), ((0, 0), (2, 2)), "wrap")
        v = map_coordinates(p.astype(F), np.meshgrid(y, x, indexing="ij"), order=1)
    return v.astype(F)


def directions(h, w):
    a = np.pi / 2 - (np.arange(h) + .5) / h * np.pi; o = (np.arange(w) + .5) / w * 2 * np.pi - np.pi
    return np.stack([np.cos(a)[:, None] * np.cos(o), np.cos(a)[:, None] * np.sin(o), np.sin(a)[:, None] * np.ones(w)]).astype(F)


def bands(v, many=5, wide=9):
    """Contrast of v at sizes of 1, 2, 4 ... pixels, averaged over the surroundings."""
    s = [v] + [blur(v, 1 << i) for i in range(many)]
    return [np.sqrt(np.maximum(blur((s[i] - s[i + 1]) ** 2, wide), 0)) for i in range(many)]


def countries(m, least):
    """m without the islands and the holes smaller than `least` pixels."""
    for low in (False, True):
        part, n = label((m > .5) != low); small = np.bincount(part.ravel(), minlength=n + 1) < least; small[0] = False
        edge = {int(i) for i in np.unique(np.concatenate([part[:, 0], part[:, -1]]))}; small[list(edge)] = False; m = np.where(small[part], float(low), m)
    return m.astype(F)


def sharpness(v, hole, soft=False):
    """How coarse the picture is, 0 sharp .. 1, and the blur in pixels that takes its rings and streaks away."""
    e = list(bands(v)); floor = max(.35, .02 * float(v[~hole].std())); r1, r2 = e[1] / (e[3] + floor), e[2] / (e[4] + floor)
    if soft: coarse, worst = 1 - smooth(.28, .50, r2), 1 - smooth(.12, .30, r2)                            # its best pictures are soft too
    else: coarse, worst = 1 - smooth(.32, .58, r1), 1 - smooth(.16, .50, r2)
    seen = blur((~hole).astype(F), 6); coarse = np.maximum(coarse, 1 - smooth(.80, .97, seen))
    coarse = smooth(.35, .65, blur(np.maximum(coarse, hole), 12))
    coarse = countries(coarse, 9000)                                                                         # spots go, countries stay
    if soft: coarse = np.maximum(coarse, smooth(.35, .55, blur(coarse, 34)))                                     # edges of pictures are lines, not ground
    coarse = smooth(.04, .62, blur(coarse, 14)); return coarse, 7 * 3 ** np.clip(worst, 0, 1)


def continued(v, known):
    """v where it is known, elsewhere its surroundings: the nearest ones count, wider ones where there are none."""
    ring = known & (blur(known.astype(F), 60) < .97); out = np.full(v.shape, np.percentile(v[ring if ring.any() else known], 60), F); known = known.astype(F)
    for s in (256, 128, 64, 32, 16, 8, 4):
        k = blur(known, s); part = blur(v * known, s) / np.maximum(k, 1e-4); t = smooth(.1, .5, k) if s > 99 else smooth(.02, .35, k); out += (part - out) * t
    return np.where(known > 0, v, out).astype(F)


def noise(d, waves, rng):
    """Smooth noise at the directions d, `waves` cells to a radius; rms one."""
    n = 96; g = rng.normal(size=(n,) * 3).astype(F); shift = rng.uniform(0, n, 3); q = np.linalg.qr(rng.normal(size=(3, 3)))[0].astype(F)
    parts = np.array_split(np.arange(d.shape[1]), 4)
    one = lambda i: map_coordinates(g, (q @ d[:, i]) * F(waves) + shift[:, None].astype(F), order=2, mode="grid-wrap", prefilter=False)
    return np.concatenate([one(i) for i in parts]) / F(.40)


def craters(z, light, d3, where, rng, share, km_pixel, gravity, largest, smallest=5):
    """Bowls, floors, peaks and rims, old ones first, on every place with where > 0. z in metres; light: brighter rays of the young."""
    h, w = z.shape; R = w / (2 * np.pi); half = np.cos((np.arange(h) + .5) / h * np.pi - np.pi / 2)
    items = []; D = largest
    while D > smallest:
        n = rng.poisson(share * 4 * np.pi * R * R / (np.pi / 4 * D * D)); u = rng.uniform(-1, 1, n); o = rng.uniform(0, w, n)
        items += [(D * 2 ** -rng.uniform(0, 1), np.arccos(u[i]) / np.pi * h, o[i], rng.uniform(.10, 1) ** 1.8) for i in range(n)]; D /= 2
    items.sort(key=lambda c: c[3] + .25 * rng.uniform() - .12 * np.log2(c[0]))
    turn = 25 * (.17 / max(gravity, .01)) ** .5                                                               # km: wider ones have floors and peaks
    for D, y, x, fresh in items:
        r = D / 2; iy = min(int(y), h - 1)
        if where[iy, int(x) % w] <= .02: continue
        reach = 2.4 * r; y0, y1 = max(0, int(y - reach)), min(h, int(y + reach) + 2); c = max(np.cos(min(abs(y / h - .5) * np.pi + reach / R, 1.56)), 1.3 / h); span = min(int(reach / c) + 2, w // 2)
        ix = np.arange(int(x) - span, int(x) + span if span == w // 2 else int(x) + span + 1) % w; sel = np.ix_(np.arange(y0, y1), ix)
        a, o = np.pi / 2 - y / h * np.pi, x / w * 2 * np.pi - np.pi
        E = (-np.sin(o), np.cos(o), 0); N = (-np.sin(a) * np.cos(o), -np.sin(a) * np.sin(o), np.cos(a)); U = (np.cos(a) * np.cos(o), np.cos(a) * np.sin(o), np.sin(a)); p = [d3[k][sel] for k in range(3)]
        dot = lambda q: p[0] * F(q[0]) + p[1] * F(q[1]) + p[2] * F(q[2]); X, Y = dot(E) * F(R / r), dot(N) * F(R / r); t = np.sqrt(X * X + Y * Y); t = np.where(dot(U) < 0, 9, t); g = np.arctan2(Y, X)
        ph = rng.uniform(0, 6.3, 5); t = t * (1 + sum(F(.032 / k ** .5) * np.sin((k + 1) * g + ph[k - 1]) for k in range(1, 6)))
        km = D * km_pixel; deep = 1000 * min(.2 * km, .2 * turn ** .55 * km ** .45, 3.2) * (.2 + .65 * fresh)
        flat = smooth(turn * .5, turn * 1.6, km); bowl = np.minimum(t * t, 1) if flat < .02 else (1 - flat) * np.minimum(t * t, 1) + flat * smooth(.50, 1.0, t)
        peak = flat * rng.uniform(0, .14) * np.exp(-(t / rng.uniform(.10, .2)) ** 2) * (1 + .5 * np.sin(3 * g + ph[2])) * (km < turn * 8); rim = .20 * deep * np.where(t < 1, np.minimum(t, 1) ** 6, np.maximum(t, 1) ** -4.0) * smooth(2.4, 1.7, t)
        inside = smooth(1.05, .80, t); z[sel] = z[sel] * (1 - .75 * inside) + (bowl + peak - 1) * deep * (t < 1) + rim
        if fresh > .86: light[sel] += (fresh - .8) * 3.2 * smooth(2.4, .6, t) * (.7 + .3 * np.sin(7 * g + ph[0]) * np.sin(4 * g + ph[1]))
        elif fresh < .5: light[sel] *= 1 - .5 * inside


def shaded(z, km_pixel, sun):
    """Slope towards the sun (east, north) of heights in metres."""
    h, w = z.shape; lat = np.maximum(np.cos((np.arange(h) + .5) / h * np.pi - np.pi / 2), 2 / h)[:, None]
    e = (np.roll(z, -1, 1) - np.roll(z, 1, 1)) / (2000 * km_pixel * lat); p = over_poles(z, 1); n = (p[:-2] - p[2:]) / (2000 * km_pixel); return -(e * sun[0] + n * sun[1])


def mend(v, hole, km, gravity, seed, craters_share=.08, sun=(-.7, .5), two=None, soft=False, rough=1., dem=None, force=1., big=.035, calm=1., north=False):
    """v: brightness as the mosaic has it, hole: nobody saw it. Returns v, how much of it is drawn (0..1) and, with dem = (heights, hole) of half
    the width, the heights too. force: contrast of the drawn slopes, big: the widest new crater, of the equator, calm: how much of the light and dark of a
    far picture is paint and not shadow, north: whatever is coarse there was never seen. two: brightness of the dark and of the bright ground, where the body has two kinds with a sharp border."""
    h, w = v.shape; pixel = 2 * np.pi * km / w; rng = np.random.default_rng(seed)
    coarse, wide = sharpness(continued(v, ~hole) if hole.any() else v, hole, soft); good = coarse < .02
    if north: hole = hole | (coarse > .5) & (np.arange(h)[:, None] < h * .5)
    known = blur(hole.astype(F), 5) < .02; base = continued(v, known) if hole.any() else v.astype(F)
    a, b = blur(base, 7), blur(base, 21); t = smooth(7, 21, wide); low = a + (b - a) * t; low += (blur(base, 120) - low) * (1 - calm); unknown = coarse
    if dem is not None:                                                                                      # heights end elsewhere than pictures do
        H, gone = dem; inside = blur(gone.astype(F), 3) < .02; full = continued(H, inside) if gone.any() else H.astype(F)
        zc = smooth(.1, .8, blur(gone.astype(F), 8))
        if gone.mean() > .2:                                                                                 # smooth plains and wide canyons are measured: heights are coarse only where the picture is as well
            far_seen = smooth(.15, .6, blur(coarse.reshape(h // 2, 2, w // 2, 2).mean((1, 3)), 10)); zc = np.maximum(np.minimum(sharpness(full, gone)[0], far_seen), zc)
        unknown = np.maximum(coarse, zc.repeat(2, 0).repeat(2, 1))
    out_there = unknown > .001
    ref = [float(np.sqrt(np.mean(e[good] ** 2))) if good.any() else 4. for e in bands(v, 4)]

    d3 = directions(h, w); d = d3[:, out_there]; field = lambda f: _put(out_there, f)
    # Heights first: folds of all sizes, bent by one another, then craters.
    z = np.zeros(int(out_there.sum()), F); lam = 90.
    seeds = iter(np.random.SeedSequence(seed).spawn(80)); new = lambda: np.random.default_rng(next(seeds))
    bend = np.stack([noise(d, w / (2 * np.pi) / 70, new()) for _ in range(3)]) * F(5 * 2 * np.pi / w); bent = d + bend; where_rough = np.clip(.75 + .45 * noise(d, w / (2 * np.pi) / 160, new()), .15, 2)
    while lam > 2.2:
        n = noise(bent, w / (2 * np.pi) / lam, new()); n = n if lam > 40 else .55 * n + .9 * (.75 - np.abs(n))                    # small folds have crests
        z += n * F(lam * pixel * 1000 * (.005 if lam > 40 else .016) * rough) * (1 if lam > 40 else where_rough); lam /= 1.9
    z = field(z); light = np.zeros_like(z)
    craters(z, light, d3, coarse, new(), craters_share, pixel, gravity, min(w * big, 150 / pixel))
    tilt = shaded(z, pixel, sun); tilt = tilt / (1 + np.abs(tilt) * 1.6)
    # Its contrast is that of the well-seen side.
    want = np.sqrt(sum(x * x for x in ref[:4 if soft else 3])) * force; have = np.sqrt(sum(np.mean(e[coarse > .9] ** 2) for e in bands(tilt, 4 if soft else 3))) if (coarse > .9).any() else 1; tilt *= want * .92 / max(have, 1e-6)
    # Light and dark: the borders of the countries fray, spots of all sizes lie on them.
    push = np.stack([sum(noise(d, w / (2 * np.pi) / l, new()) * F(l * k) for l, k in ((34., .20), (13., .12), (5., .09))) for _ in range(3)]) * F(2 * np.pi / w); q = d + push; q /= np.linalg.norm(q, axis=0)
    y = (np.pi / 2 - np.arcsin(np.clip(q[2], -1, 1))) / np.pi * h - .5; x = (np.arctan2(q[1], q[0]) + np.pi) / (2 * np.pi) * w - .5
    moved = map_coordinates(np.pad(low, ((0, 0), (1, 1)), "wrap"), [np.clip(y, 0, h - 1), x % w + 1], order=1, mode="nearest")
    spots = sum(noise(d, w / (2 * np.pi) / l, new()) * F(k) for l, k in ((26., .45), (12., .5), (5.5, .5), (2.8, .4)))
    if two:
        dark, bright = two; m = (moved - dark) / (bright - dark); crisp = dark + (bright - dark) * smooth(-.30, .30, m - .5 + .17 * spots - .00006 * z[out_there]); near = np.clip(m, 0, 1) * (1 - np.clip(m, 0, 1)) * 4
        moved = moved + (crisp - moved) * near * (.80 - .45 * smooth(.45, 1, blur(hole.astype(F), 70)[out_there]))
    detail = field(moved + spots * want * .30) + np.clip(light, 0, 1) * want * 1.1
    # In the dark, slopes show as much as frost lies on them: contrast goes with the brightness.
    level = float(low[good].mean()) if good.any() else float(low.mean()); gain = np.clip(low / level, .45, 1.25)
    new_v = detail + tilt * gain; v2 = base + (new_v - base) * coarse
    if dem is None: return np.clip(v2, 0, 255), coarse, None
    far = blur(full, 14); new_z = full + (far + z.reshape(h // 2, 2, w // 2, 2).mean((1, 3)) - full) * zc
    low_z = float(H[~gone].min()); new_z = np.where(zc > 0, low_z + 250 * np.logaddexp(0, (new_z - low_z) / 250), new_z)         # no deeper than the deepest measured place
    return np.clip(v2, 0, 255), coarse, (new_z.astype(F), zc)


def _put(mask, values):
    out = np.zeros(mask.shape, F); out[mask] = values; return out
