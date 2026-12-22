"""What the famous buildings are made of: nineteen seamless squares of 1024 dots, drawn here from nothing, no photograph in them.

    python stuffs.py OUT_FOLDER [name ...]

One WebP a stuff, three squares one under another: the look (square root of linear; where the tint is full its square has a mean of one half and
is multiplied by the colour of the wall), the form (normal x and y, roughness), and what is left (tint share, height, gloss of metal).
SIZE is how many metres a square covers; Landmarks.h has the same table.
"""
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw

from kit import STUFFS

N = 1024
SIZE = dict(brick=2.24, plaster=3., ashlar=2.88, paint=2., seam=2.4, scales=1.44, gold=1., lead=2.4, glass=1.2, iron=1.6, flowers=1., rubble=3.2, wood=1.6, copper=2., concrete=3.6, cast=2.4, lime=2.24, panel=3.72, incertum=2.4, basalt=4.8, tiles=2.4)
X, Y = np.meshgrid((np.arange(N) + .5) / N, (np.arange(N) + .5) / N)


def fog(seed, low, high, slope=1.):
    """Seamless noise between two frequencies, mean 0, spread 1."""
    r = np.random.default_rng(seed); f = np.fft.fftfreq(N, 1 / N); k = np.hypot(*np.meshgrid(f, f)); a = np.where((k >= low) & (k <= high), 1 / np.maximum(k, 1) ** slope, 0); v = np.fft.ifft2(np.fft.fft2(r.standard_normal((N, N))) * a).real; return ((v - v.mean()) / v.std()).astype(np.float32)


def streaks(seed, fine=40, long=2.5):
    """Runs of rain, up and down."""
    r = np.random.default_rng(seed); f = np.fft.fftfreq(N, 1 / N); kx, ky = np.meshgrid(f, f); a = np.exp(-(ky / long) ** 2) * np.exp(-(kx / fine) ** 2) * (np.abs(kx) > 1); v = np.fft.ifft2(np.fft.fft2(r.standard_normal((N, N))) * a).real; return ((v - v.mean()) / v.std()).astype(np.float32)


def step(a, b, v):
    t = np.clip((v - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)


def cells(courses, widths, seed, joint, ragged=.0, bond=True):
    """Blocks in courses: number of the block, distance to its edge in metres; widths: how many a course has (or a pair: random), joint in shares."""
    r = np.random.default_rng(seed); yy = (Y + ragged * fog(seed + 5, 3, 40, 1.) * .0006) % 1; xx = (X + ragged * fog(seed + 6, 3, 40, 1.) * .0006) % 1; c = np.floor(yy * courses).astype(int) % courses; fy = yy * courses - np.floor(yy * courses); ident = np.zeros((N, N), int); ex = np.zeros((N, N)); w = np.ones((N, N)); base = 0
    for k in range(courses):
        m = c == k; n = widths if isinstance(widths, int) else int(r.integers(widths[0], widths[1] + 1)); cut = np.arange(n) / n + ((k % 2) * .5 / n if bond else 0)
        if not isinstance(widths, int):
            cut = np.sort((np.arange(n) + r.uniform(-.28, .28, n)) / n + r.uniform()) % 1; cut.sort()
        x = xx[m]; cut = np.sort(cut % 1); j = (np.searchsorted(cut, x, 'right') - 1) % n; a = cut[j]; b = cut[(j + 1) % n]; wide = (b - a) % 1; wide = np.where(wide == 0, 1, wide); t = ((x - a) % 1); ident[m] = base + j; ex[m] = np.minimum(t, wide - t); w[m] = wide; base += n
    return ident, ex, np.minimum(fy, 1 - fy) / courses, base


def slopes(h, metres, size):
    """The normal of a relief `h` metres high."""
    d = size / N; gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * metres / (2 * d); gy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * metres / (2 * d); l = np.sqrt(gx * gx + gy * gy + 1); return np.stack([-gx / l, gy / l], -1)      # y upwards on the wall, rows go down


def rgb(h):
    c = np.array([int(h[i:i + 2], 16) for i in (1, 3, 5)]) / 255; return np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)


def flat(v):
    return np.repeat(np.asarray(v, np.float32)[..., None], 3, -1)


def out(folder, name, color, relief, metres, rough, tint, metal=0.):
    n = slopes(relief, metres, SIZE[name]); one = np.ones((N, N)); s = np.zeros((3 * N, N, 3)); s[:N] = np.sqrt(np.clip(color, 0, 1)); s[N:2 * N, :, :2] = n * .5 + .5; s[N:2 * N, :, 2] = rough * one
    lo, hi = relief.min(), relief.max(); s[2 * N:, :, 0] = tint * one; s[2 * N:, :, 1] = (relief - lo) / max(hi - lo, 1e-9); s[2 * N:, :, 2] = metal * one; im = Image.fromarray((np.clip(s, 0, 1) * 255 + .5).astype(np.uint8)); im.save(f'{folder}/{name}.webp', quality=84, method=6); print(name, im.size, os.path.getsize(f'{folder}/{name}.webp') // 1024, 'KB', flush=True)


def masonry(folder, name, courses, widths, seed, joint, deep, grain, spread, mortar, rough, chip=.5, soot=.12, warm=(.06, .0, -.05), tool=0., painted=0.):
    size = SIZE[name]; ident, ex, ey, n = cells(courses, widths, seed, joint, 1.); r = np.random.default_rng(seed + 1); worn = fog(seed + 2, 4, 60, 1.1); edge = np.minimum(ex, ey) * size + worn * .0012 * chip * 2; body = step(joint * .35, joint * .9 + .002, edge); round_ = step(joint * .5, joint * 1.2 + .012, edge)
    tone = r.normal(0, 1, n)[ident]; lean = r.normal(0, 1, n)[ident] * (X * 2 - 1) * .1; fine = fog(seed + 3, 60, 500, .4); mid = fog(seed + 4, 8, 90, 1.); pits = step(1.9, 2.6, fog(seed + 9, 90, 420, .5)); h = body * (.55 + .35 * round_) + r.normal(0, .06, n)[ident] * body + lean * body + fine * .035 * grain + mid * .03 * grain - pits * .22 * grain * body
    if tool:
        ang = r.uniform(-.5, .5, n)[ident]; h += body * tool * .05 * np.sin((X * np.cos(ang) + Y * np.sin(ang)) * 2 * math.pi * 170 + fine)
    v = .5 * np.exp(tone * spread + mid * .07 + fine * .05 - pits * .35); dirt = np.exp(-soot * np.maximum(streaks(seed + 7), 0) - soot * .6 * np.maximum(fog(seed + 8, 1, 7, 1.), 0)); tint = body * (1 - pits * .5); second = r.normal(0, 1, n)[ident][..., None] * np.array(warm); stone = flat(v) * (1 + second * body[..., None]); m = rgb(mortar) * flat(np.exp(fine * .13 + mid * .1)); t = (tint * (1 - painted) + painted)[..., None]
    c = (stone * tint[..., None] + (m if not painted else m) * (1 - tint[..., None])) * flat(dirt); out(folder, name, c, h, deep, np.clip(rough + mid * .03 + fine * .02 - .05 * round_, 0, 1), t[..., 0])


def brick(f): masonry(f, 'brick', 28, 8, 11, .010, .011, 1., .17, '#b3a390', .84, .7, .16, (.05, .0, -.03))
def ashlar(f): masonry(f, 'ashlar', 8, (3, 5), 23, .007, .008, .8, .085, '#b7ab92', .80, .8, .22, (.045, .0, -.05), tool=.6)
def rubble(f): masonry(f, 'rubble', 7, (4, 6), 37, .018, .028, 1.6, .14, '#8d877b', .88, 1.2, .25, (.04, .0, -.03))


def plaster(f):
    fine, mid, big = fog(41, 80, 500, .3), fog(42, 6, 80, 1.1), fog(43, 1, 8, 1.); flake = step(1.35, 1.6, fog(44, 5, 70, .9) + .25 * big); crack = 1 - step(.0, .035, np.abs(fog(45, 2, 34, 1.2))); crack *= step(.5, 1.2, fog(46, 1, 6, 1.)); h = .5 + fine * .05 + mid * .13 + big * .06 - flake * .5 - crack * .5; rain = np.maximum(streaks(47, 60, 2.), 0)
    v = .5 * np.exp(mid * .035 + fine * .02 - rain * .055 - np.maximum(big, 0) * .05 - crack * .35); c = flat(v) * (1 - flake[..., None]) + rgb('#b9a68c') * flat(np.exp(fine * .1)) * flake[..., None]; c = c * (1 - (rain * .02)[..., None] * np.array([0, .5, 1.5])); out(f, 'plaster', c, h, .006, .82 + mid * .03, 1 - flake * .85)


def lime(f):
    """Fresh whitewash over brickwork: the courses just show, no stains, no bare spots."""
    _, ex, ey, _ = cells(28, 8, 11, .010, 1.); worn = fog(181, 5, 60, 1.); edge = np.minimum(ex, ey) * SIZE['lime'] + worn * .0014; body = step(.001, .013, edge); fine, mid, big = fog(182, 80, 500, .3), fog(183, 6, 80, 1.1), fog(184, 1, 6, 1.); rain = np.maximum(streaks(185, 60, 2.), 0)
    brush = fog(186, 20, 260, .8); v = .5 * np.exp(mid * .014 + fine * .008 + brush * .008 - (1 - body) * .055 - rain * .022 - np.maximum(big, 0) * .015); out(f, 'lime', flat(v), body * .5 + fine * .04 + mid * .1 + brush * .05, .004, .86 + mid * .02, 1.)


def panel(f):
    """Limestone sawn into large even plates with thin joints, as the towers of the thirties wear it."""
    ident, ex, ey, n = cells(4, 3, 29, .006); tone = np.random.default_rng(30).normal(0, .035, n)[ident]; edge = np.minimum(ex, ey) * SIZE['panel']; body = step(.001, .009, edge); fine, mid, big = fog(191, 90, 500, .3), fog(192, 6, 90, 1.), fog(193, 1, 6, 1.); rain = np.maximum(streaks(194, 50, 2.5), 0); pits = step(1.9, 2.6, fog(195, 90, 400, .4))
    v = .5 * np.exp(mid * .022 + fine * .02 + tone - (1 - body) * .30 - rain * .04 - np.maximum(big, 0) * .03 - pits * .12); out(f, 'panel', flat(v) * (1 + big[..., None] * np.array([.012, 0, -.02])), body * .5 + fine * .05 + mid * .08 - pits * .2, .005, .80 + mid * .02, 1.)


def cast(f):
    """Carved stone: no joints, weather and a crust of soot where no rain comes."""
    fine, mid, big = fog(51, 90, 500, .3), fog(52, 6, 90, .9), fog(53, 1, 7, 1.); pits = step(1.7, 2.5, fog(54, 60, 380, .5)); rain = np.maximum(streaks(55, 50, 2.), 0); v = .5 * np.exp(mid * .06 + fine * .04 - pits * .3 - rain * .09 - np.maximum(big, 0) * .09); out(f, 'cast', flat(v) * (1 + big[..., None] * np.array([.02, 0, -.03])), .5 + mid * .15 + fine * .05 - pits * .5, .006, .83 + mid * .03, 1.)


def concrete(f):
    fine, mid, big = fog(61, 90, 500, .3), fog(62, 5, 80, 1.), fog(63, 1, 6, 1.); seams = np.minimum(np.abs((Y * 3) % 1 - .5), .5) * SIZE['concrete'] / 3; line = step(.0, .006, np.abs(((Y * 3 + .5) % 1) - .5) * 1.2); holes = step(2.3, 2.8, fog(64, 60, 200, .4)); rain = np.maximum(streaks(65, 45, 1.6), 0); v = .5 * np.exp(mid * .05 + fine * .03 - (1 - line) * .3 - rain * .1 - np.maximum(big, 0) * .08 - holes * .5); out(f, 'concrete', flat(v), .5 + mid * .1 + fine * .05 - (1 - line) * .4 - holes * .5, .006, .85, 1.)


def paint(f):
    """Painted sheet: soft dents, dust, scratches, no seams, for the skins of domes bring their own."""
    fine, mid, big = fog(71, 120, 500, .2), fog(72, 5, 40, 1.3), fog(73, 1, 6, 1.); chips = step(2.3, 2.7, fog(74, 25, 200, .7) + .3 * big); rain = np.maximum(streaks(75, 50, 2.), 0); v = .5 * np.exp(mid * .025 + fine * .012 - rain * .07 - np.maximum(big, 0) * .05); c = flat(v) * (1 - chips[..., None] * .8) + rgb('#6d6a62') * chips[..., None] * .8; out(f, 'paint', c, .5 + mid * .16 + fine * .015 - chips * .15, .004, np.clip(.40 + rain * .06 + fine * .015 + mid * .03, 0, 1), 1 - chips * .8)


def seam(f):
    """Sheets with standing seams, 60 cm wide, joined across at different heights."""
    k = 4; u = X * k; j = np.floor(u).astype(int) % k; t = np.abs((u + .5) % 1 - .5) * SIZE['seam'] / k; ridge = np.exp(-(t / .011) ** 4); off = np.array([.1, .62, .35, .86])[j]; s = np.abs((Y - off + .5) % 1 - .5) * SIZE['seam']; lap = np.exp(-(s / .012) ** 2) * (1 - ridge); fine, mid, big = fog(81, 120, 500, .2), fog(82, 3, 24, 1.3), fog(83, 1, 6, 1.); r = np.random.default_rng(8); tone = r.normal(0, .05, 4)[j]; rain = np.maximum(streaks(84, 60, 2.), 0); rust = step(1.9, 2.6, fog(85, 6, 120, .9) + lap * .8)
    v = .5 * np.exp(tone + mid * .035 + fine * .02 - rain * .1 - np.maximum(big, 0) * .06 - lap * .12 + ridge * .08); c = flat(v) * (1 - rust[..., None] * .6) + rgb('#7a4a2c') * rust[..., None] * .6; out(f, 'seam', c, .1 + ridge * .8 + lap * .1 + mid * .04, .024, np.clip(.46 + rain * .05 + rust * .3 + mid * .02, 0, 1), 1 - rust * .6)


def scales(f):
    """Glazed tiles like the scales of a fish, 16 by 12 cm to be seen."""
    size = SIZE['scales']; nx, ny = 9, 12; h = np.zeros((N, N)); ident = np.zeros((N, N), int); best = np.full((N, N), -1.)
    for row in range(2):      # each tile hangs over the two below
        yy = Y * ny; k = np.floor(yy) + row; x = X * nx + (k % 2) * .5; i = np.floor(x); a = (x - i - .5); d = yy - (k - 1)
        low = 1.45 + .5 * np.sqrt(np.maximum(1 - (2 * a) ** 2, 0)) - .5; on = (np.abs(a) < .485) & (d < low + .0) & (d >= 0); z = .25 + .5 * d / 2 + .10 * np.sqrt(np.maximum(1 - (2 * a) ** 2, 0)) - .12 * step(.07, 0, low - d); take = on & (z > best); best = np.where(take, z, best); ident = np.where(take, ((k % ny) * nx + i % nx).astype(int), ident)
    h = np.where(best < 0, 0, best); r = np.random.default_rng(9); tone = r.normal(0, .16, nx * ny)[ident % (nx * ny)]; fine, mid = fog(91, 100, 500, .3), fog(92, 3, 40, 1.2); lost = step(2.2, 2.6, fog(93, 30, 200, .7)); v = .5 * np.exp(tone + mid * .06 + fine * .02 - (best < 0) * 1.4); c = flat(v) * (1 - lost[..., None]) + rgb('#8d5a42') * lost[..., None]; out(f, 'scales', c, h + mid * .02, .030, np.clip(.24 + mid * .04 + lost * .5, 0, 1), 1 - lost)


def gold(f):
    k = 10; i = (np.floor(X * k) + k * np.floor(Y * k)).astype(int); r = np.random.default_rng(10); tone = r.normal(0, .05, k * k)[i]; e = np.minimum(np.abs((X * k + .5) % 1 - .5), np.abs((Y * k + .5) % 1 - .5)); fine, mid = fog(101, 60, 400, .5), fog(102, 3, 30, 1.2); lap = np.exp(-(e / .02) ** 2); v = .5 * np.exp(tone + mid * .04 - lap * .06 + fine * .02); out(f, 'gold', flat(v), .5 + mid * .2 + lap * .05 + fine * .02, .002, np.clip(.24 + mid * .03 + np.abs(tone) * .6 + fine * .02, 0, 1), 1., 1.)


def lead(f):
    """Lead sheets with rolls every 60 cm, grey with a white bloom."""
    k = 4; u = X * k; j = np.floor(u).astype(int) % k; t = np.abs((u + .5) % 1 - .5) * SIZE['lead'] / k; roll = np.sqrt(np.maximum(1 - (t / .028) ** 2, 0)); off = np.array([0, .5, .25, .75])[j]; s = ((Y - off) % 1); s = np.minimum(s, 1 - s) * SIZE['lead']; lap = step(.02, .0, s) * (1 - roll); fine, mid, big = fog(111, 80, 500, .3), fog(112, 3, 60, 1.1), fog(113, 1, 7, 1.); rain = streaks(114, 70, 2.); v = .5 * np.exp(mid * .08 + rain * .08 + big * .05 + fine * .03 - lap * .25); out(f, 'lead', flat(v) * (1 + rain[..., None] * np.array([-.01, 0, .02])), .2 + roll * .7 + lap * .1 + mid * .05, .034, np.clip(.55 + mid * .05 + rain * .03, 0, 1), 1., .08)


def glass(f):
    """Panes in lead: squares of 15 cm, none quite plane."""
    k = 8; i = (np.floor(X * k) + k * np.floor(Y * k)).astype(int); r = np.random.default_rng(12); e = np.minimum(np.abs((X * k + .5) % 1 - .5), np.abs((Y * k + .5) % 1 - .5)) * SIZE['glass'] / k; came = step(.008, .004, e); ax, ay = r.normal(0, 1, (2, k * k)); fx, fy = X * k % 1 - .5, Y * k % 1 - .5; mid = fog(121, 3, 30, 1.2); h = .4 + (ax[i] * fx + ay[i] * fy) * .12 + mid * .02 + came * .5; tone = r.normal(0, .3, k * k)[i]; dust = np.maximum(streaks(122, 60, 2.), 0); v = .5 * np.exp(tone + mid * .08); c = flat(v) * (1 - came[..., None]) + .05 * came[..., None]; out(f, 'glass', c, h, .012, np.clip(.08 + came * .5 + dust * .03, 0, 1), 1 - came)


def iron(f):
    """Riveted plates under many coats of paint."""
    s = SIZE['iron']; k = 2; ex = np.abs((X * k + .5) % 1 - .5) * s / k; ey = np.abs((Y * k + .5) % 1 - .5) * s / k; h = np.where(np.minimum(ex, ey) < .055, .55, .25)
    for d in (.03,):
        for a, e in ((X, ey), (Y, ex)):
            p = ((a * 16) % 1 - .5) * s / 16; q = np.hypot(p, e - d); h = np.maximum(h, .55 + .45 * np.sqrt(np.maximum(1 - (q / .013) ** 2, 0)) * (q < .013))
    fine, mid, big = fog(131, 90, 500, .3), fog(132, 4, 60, 1.1), fog(133, 1, 6, 1.); rust = step(1.7, 2.3, fog(134, 8, 160, .9) + .5 * (h < .3) * 0); rain = np.maximum(streaks(135, 60, 2.), 0); v = .5 * np.exp(mid * .05 + fine * .02 - rain * .09 - np.maximum(big, 0) * .05); c = flat(v) * (1 - rust[..., None] * .7) + rgb('#6b3b22') * rust[..., None] * .7; out(f, 'iron', c, h + mid * .015, .018, np.clip(.45 + rust * .35 + mid * .03, 0, 1), 1 - rust * .7)


def wood(f):
    k = 8; j = np.floor(X * k).astype(int); r = np.random.default_rng(14); e = np.abs((X * k + .5) % 1 - .5) / k * SIZE['wood']; gap = step(.004, .001, e); q = np.fft.ifft2(np.fft.fft2(r.standard_normal((N, N))) * np.exp(-(np.fft.fftfreq(N, 1 / N)[:, None] / 5) ** 2) * (np.abs(np.fft.fftfreq(N, 1 / N))[None] > 12) / (1 + np.abs(np.fft.fftfreq(N, 1 / N))[None] / 80)).real; q = q / q.std(); tone = r.normal(0, .15, k)[j]; mid = fog(141, 2, 30, 1.); v = .5 * np.exp(tone + q * .11 + mid * .08 - gap * 1.6); out(f, 'wood', flat(v), .6 + q * .06 - gap * .6, .008, .78 + q * .02, 1.)


def copper(f):
    fine, mid, big = fog(151, 90, 500, .3), fog(152, 3, 70, 1.), fog(153, 1, 8, 1.); rain = streaks(154, 60, 1.8); v = .5 * np.exp(mid * .1 + rain * .12 + big * .08 + fine * .04); out(f, 'copper', flat(v) * (1 + (rain * .05 + mid * .04)[..., None] * np.array([1.2, 0, -.2])), .5 + mid * .1 + fine * .04, .004, np.clip(.62 + mid * .05, 0, 1), 1., .15)


def flowers(f):
    """The painted herbs of the seventeenth century: scrolls of green and red with a flower in every turn, on lime."""
    q = 2; im = Image.new('RGB', (N * q, N * q), '#e4dccb'); d = ImageDraw.Draw(im); red, green, dark, ochre = '#a5402f', '#4d7a55', '#6e2c22', '#c0913f'
    def dot(x, y, r, c, squash=1., turn=0.):
        p = [(x + r * math.cos(t) * math.cos(turn) - r * squash * math.sin(t) * math.sin(turn), y + r * math.cos(t) * math.sin(turn) + r * squash * math.sin(t) * math.cos(turn)) for t in np.linspace(0, 2 * math.pi, 20)[:-1]]
        for a in (-1, 0, 1):
            for b in (-1, 0, 1):
                d.polygon([((u + a) * N * q, (v + b) * N * q) for u, v in p], fill=c)
    def flower(x, y, s, a, b):
        for k in range(8):
            t = k * math.pi / 4; dot(x + s * .62 * math.cos(t), y + s * .62 * math.sin(t), s * .42, a, .55, t)
        for k in range(8):
            t = (k + .5) * math.pi / 4; dot(x + s * .42 * math.cos(t), y + s * .42 * math.sin(t), s * .2, b, .5, t)
        dot(x, y, s * .24, ochre); dot(x, y, s * .11, dark)
    for cx, cy, w, a, b in ((.25, .25, 1, red, green), (.75, .25, -1, green, red), (.25, .75, -1, green, red), (.75, .75, 1, red, green)):
        for k in range(150):      # the scroll
            t = k / 149; r = .215 - .15 * t; g = w * (t * 2 * math.pi * 1.35) + (0 if w > 0 else math.pi); x, y = cx + r * math.cos(g), cy + r * math.sin(g); dot(x, y, .0085 * (1.25 - .5 * t), green if a == red else dark)
            if k % 17 == 5:
                for s in (1, -1):
                    h = g + s * .55 + (0 if s > 0 else math.pi) * 0; e = r + s * .035; dot(cx + e * math.cos(g + .1 * w), cy + e * math.sin(g + .1 * w), .034 if s < 0 else .038, a if s > 0 else b, .42, g + w * 1.1)
        flower(cx, cy, .068, a, b)
    for x, y in ((0, 0), (.5, .5), (.5, 0), (0, .5)):
        flower(x, y, .042, ochre, red)
    im = im.resize((N, N), Image.LANCZOS); c = np.asarray(im, np.float32) / 255; c = np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4); fine, mid = fog(161, 80, 500, .3), fog(162, 4, 60, 1.); lost = step(1.3, 1.9, mid + fine * .3)[..., None] * .7; c = (c * (1 - lost) + rgb('#d9cfbb') * lost) * flat(np.exp(mid * .05 + fine * .03)); out(f, 'flowers', c, .5 + mid * .1 + fine * .05, .004, .84, 0.)


def stones(seed, count, stretch=1.):
    """Seamless irregular stones: the number of the stone at each dot and how far its edge is, in shares of the square."""
    from scipy.spatial import cKDTree
    r = np.random.default_rng(seed); k = int(round(count ** .5)); g = np.stack(np.meshgrid(np.arange(k), np.arange(k)), -1).reshape(-1, 2); p = (g + .5 + r.uniform(-.42, .42, g.shape)) / k; n = len(p)
    around = np.array([(i, j) for i in (-1, 0, 1) for j in (-1, 0, 1)]); every = np.concatenate([p + d for d in around]) * (1, stretch); bend = np.stack([fog(seed + 1, 3, 60, 1.2), fog(seed + 2, 3, 60, 1.2)], -1) * .0035
    q = np.stack([X, Y], -1) + bend; tree = cKDTree(every); d, i = tree.query((q * (1, stretch)).reshape(-1, 2), k=3); a, b, c = (every[i[:, j]] for j in range(3)); at = (q * (1, stretch)).reshape(-1, 2)
    edge = lambda u, v: (((u + v) / 2 - at) * (v - u)).sum(1) / np.linalg.norm(v - u, axis=1)
    return (i[:, 0] % n).reshape(N, N), np.minimum(edge(a, b), edge(a, c)).reshape(N, N), n


def incertum(f):
    """Opus incertum: fist-sized lava, limestone of the Sarno and red cruma in grey lime mortar, worn by nineteen centuries and by restorers."""
    ident, e, n = stones(171, 19 * 19, 1.18); r = np.random.default_rng(172); size = SIZE['incertum']; fine, mid, big = fog(173, 80, 500, .35), fog(174, 6, 90, 1.), fog(175, 1, 7, 1.); e = e * size + mid * .002
    body = step(.008, .017, e); dome = np.sqrt(np.clip(e / .05, 0, 1)); pits = step(1.3, 2.1, fog(176, 50, 300, .5)); kind = r.choice(4, n, p=(.58, .22, .09, .11))[ident]; tone = r.normal(0, .2, n)[ident]
    kinds = np.array([rgb(c) for c in ('#5c5853', '#938870', '#6a4c41', '#7f725c')])[kind]; stone = kinds * flat(np.exp(tone + mid * .09 + fine * .07 - pits * .5)); mortar = rgb('#8f8571') * flat(np.exp(fine * .1 + mid * .1)); c = stone * body[..., None] + mortar * (1 - body[..., None])
    lichen = step(1.2, 1.9, fog(177, 6, 120, .8) + .5 * big)[..., None] * .55; c = c * (1 - lichen) + rgb('#b9b39c') * lichen; c = c * flat(np.exp(-.10 * np.maximum(streaks(178), 0) - .10 * np.maximum(big, 0)))
    h = body * (.45 + .5 * dome) + r.normal(0, .08, n)[ident] * body + mid * .03 + fine * .03 - pits * .2 * body; out(f, 'incertum', c, h, .022, np.clip(.88 + mid * .03, 0, 1), .22)


def basalt(f):
    """The streets: slabs of lava, many-cornered, fitted, polished by feet."""
    ident, e, n = stones(181, 7 * 7); r = np.random.default_rng(182); size = SIZE['basalt']; fine, mid, big = fog(183, 90, 500, .35), fog(184, 6, 90, 1.), fog(185, 1, 8, 1.); e = e * size + mid * .004
    body = step(.008, .022, e); dome = 1 - (1 - np.clip(e / .13, 0, 1)) ** 2.2; pits = step(1.7, 2.5, fog(186, 60, 400, .5)); tone = r.normal(0, .13, n)[ident]; tint = r.normal(0, 1, n)[ident][..., None] * np.array([.035, .0, -.03])
    c = rgb('#7b7873') * flat(np.exp(tone + mid * .08 + fine * .06 - pits * .3 - .06 * big)) * (1 + tint); dirt = rgb('#8a7c66') * flat(np.exp(fine * .12 + mid * .12)); c = c * body[..., None] + dirt * (1 - body[..., None])
    h = body * (.25 + .7 * dome) + (r.normal(0, .05, n)[ident] + r.normal(0, 1, n)[ident] * (X - .5) * .05) * body + mid * .025 + fine * .012 - pits * .08; out(f, 'basalt', c, h, .034, np.clip(.78 - .1 * dome + pits * .15 + mid * .03, 0, 1), .25)


def tiles(f):
    """Roman roofs of today's shelters: flat tegulae with raised rims, imbrices over the joints; ridge upwards."""
    size = SIZE['tiles']; cols, rows = 5, 6; u = X * cols; k = np.floor(u).astype(int) % cols; fx = np.abs(u - np.floor(u) - .5) * size / cols; v = (1 - Y) * rows; j = np.floor(v).astype(int) % rows; fy = v - np.floor(v); r = np.random.default_rng(191); wide = .075 + .012 * (1 - fy)
    cover = fx < wide; arch = np.sqrt(np.clip(1 - (fx / wide) ** 2, 0, 1)) * cover; shelf = (1 - fy) * .16; h = np.where(cover, .35 + .55 * arch, .14) + shelf; ident = (j * cols + k) * 2 + cover; fine, mid, big = fog(192, 70, 500, .4), fog(193, 5, 80, 1.), fog(194, 1, 7, 1.); tone = r.normal(0, .17, cols * rows * 2)[ident]; tint = r.normal(0, 1, cols * rows * 2)[ident][..., None] * np.array([.09, 0, -.08]); gap = step(.05, .0, fy) * .5 + step(.012, .0, np.abs(fx - wide)) * .5
    c = rgb('#8f6c5a') * flat(np.exp(tone + mid * .12 + fine * .07 - gap * .9 - .1 * np.maximum(big, 0))) * (1 + tint); moss = step(1., 2., mid + .7 * big)[..., None] * .55; c = c * (1 - moss) + rgb('#6f6a55') * moss; out(f, 'tiles', c, h + fine * .008 + mid * .01, .085, .86, .3)


if __name__ == '__main__':
    os.makedirs(sys.argv[1], exist_ok=True)
    for n in sys.argv[2:] or STUFFS:
        globals()[n](sys.argv[1])
    # What a stuff is from afar, for Stuffs.h.
    if len(sys.argv) == 2:
        rows = [np.asarray(Image.open(f'{sys.argv[1]}/{n}.webp').convert('RGB'), np.float64).reshape(3, -1, 3) / 255 for n in STUFFS]; row = lambda v: ','.join(f'{x:.3f}' for x in v); m = [(np.sqrt((r[0] ** 2).mean(0)), r[1].mean(0), r[2].mean(0)) for r in rows]
        print(f'const vec4 stuffLook[{len(m)}]=vec4[{len(m)}](' + ','.join(f'vec4({row((*l, k[0]))})' for l, f, k in m) + ');\nconst vec2 stuffMore[%d]=vec2[%d](' % (len(m), len(m)) + ','.join(f'vec2({row((f[2], k[2]))})' for l, f, k in m) + ');\nconst float stuffSize[%d]=float[%d](' % (len(m), len(m)) + ','.join(f'{SIZE[n]:.3f}' for n in STUFFS) + ');')
