"""Writes examples/planet/PlumeTables.h: the geysers of Enceladus and the tiger stripes they stand on.

    python3 tools/world/plumes.py [CHECK.png]        needs numpy, scipy, Pillow

The table is table 2 of Porco, DiNino, Nimmo 2014 (doi:10.1088/0004-6256/148/3/45): number, degrees south, degrees west, tilt from the
vertical, its azimuth. Its longitudes are of Voyager's system; the paper says that the IAU system differs by 3.5 degrees. Turned by
as much they lie closest to the stripes of our picture, which was tried for every angle from -10 to 10.
The stripes are the darkest way along lines drawn by hand on the picture the viewer shows.
"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import gaussian_filter, map_coordinates

ROOT = Path(__file__).resolve().parents[2]
TURN = -3.5
TABLE = """
  01 75.82 56.78 28 36 | 02 75.93 57.43 3 341 | 03 76.25 58.64 10 236 | 04 76.81 62.59 12 160 | 05 77.56 65.19 33 234 | 06 78.44 70.08 20 143
  07 80.24 81.40 7 184 | 08 81.08 83.31 2 14 | 09 81.98 88.83 1 260 | 10 83.08 98.01 47 262 | 11 83.07 104.90 10 246 | 12 83.20 116.30 20 124
  13 82.85 128.22 29 280 | 14 82.55 135.22 38 293 | 15 82.17 146.37 29 241 | 16 81.29 155.01 15 216 | 17 80.62 161.11 13 312 | 18 79.04 173.53 20 234
  19 77.51 176.84 15 220 | 20 76.72 178.43 4 144 | 21 76.17 183.83 10 107 | 22 72.59 180.39 8 97 | 23 72.81 199.92 3 15 | 24 71.51 201.00 8 72
  25 75.30 33.31 6 344 | 26 75.99 32.75 8 85 | 27 77.18 30.20 12 250 | 28 77.95 30.64 10 62 | 29 78.76 31.73 8 117 | 30 79.18 29.44 30 12
  31 80.38 29.65 6 9 | 32 81.16 25.96 3 208 | 33 82.83 22.04 11 248 | 34 84.42 17.36 8 229 | 35 84.40 16.76 31 299 | 36 85.15 11.87 13 156
  37 86.19 11.50 4 62 | 38 86.98 6.89 3 95 | 39 88.25 358.17 3 182 | 40 88.72 339.63 4 44 | 41 89.21 322.42 62 6 | 42 88.80 272.23 4 102
  43 87.85 239.35 24 42 | 44 86.14 232.38 21 44 | 45 84.00 228.81 10 279 | 46 82.98 226.93 5 120 | 47 80.76 230.20 14 62 | 48 79.02 228.28 14 247
  49 77.64 228.12 23 77 | 50 75.69 229.55 12 234 | 51 72.45 227.42 17 262 | 52 71.42 224.77 13 47 | 53 70.92 225.61 21 266 | 54 77.70 16.09 6 254
  55 78.54 18.00 5 245 | 56 79.52 13.81 2 205 | 57 80.46 13.78 10 33 | 58 81.72 14.73 12 42 | 59 82.69 15.80 8 229 | 60 76.11 348.33 11 183
  61 76.56 343.99 12 179 | 62 77.50 339.72 11 181 | 63 77.96 336.33 7 273 | 64 77.94 332.02 6 359 | 65 78.88 327.56 54 127 | 66 78.56 323.82 24 339
  67 78.82 321.01 7 343 | 68 79.69 314.97 4 72 | 69 79.86 310.73 7 20 | 70 80.25 304.77 5 38 | 71 80.31 302.85 35 277 | 72 79.90 294.38 56 111
  73 80.32 291.57 23 184 | 74 80.49 283.19 6 355 | 75 79.97 277.06 8 323 | 76 79.82 272.63 19 73 | 77 77.95 263.80 22 234 | 78 76.99 260.62 31 101
  79 76.39 255.44 4 223 | 80 75.14 251.73 11 267 | 81 73.14 249.07 9 268 | 82 72.43 246.77 27 74 | 83 71.97 337.85 13 355 | 84 72.87 337.20 7 2
  85 73.60 336.59 10 360 | 86 74.64 336.34 13 6 | 87 75.55 333.09 12 9 | 88 76.55 329.33 12 51 | 89 75.07 116.16 7 157 | 90 74.56 153.20 14 223
  91 73.17 156.72 20 82 | 92 70.56 164.46 23 85 | 93 69.58 165.51 21 84 | 94 74.10 184.81 9 106 | 95 74.07 199.21 42 277 | 96 72.99 33.13 60 49
  97 74.04 32.78 7 263 | 98 75.95 131.55 5 239 | 99 71.24 30.85 0 0 | 100 73.94 107.27 0 0
"""
# Pixels of a view from below the south pole, 1400 wide, 22 degrees to its edge, longitude 0 up, east to the right.
ROUGH = {
    'damascus': [(690,228),(745,290),(800,345),(868,405),(885,460),(910,530),(940,595),(975,670),(1030,705),(1095,765),(1150,850),(1200,893),(1240,945)],
    'damascus2': [(862,140),(862,230),(872,330),(878,410)],
    'baghdad': [(345,285),(390,330),(450,385),(520,460),(600,525),(650,580),(680,640),(703,695),(760,740),(845,822),(925,895),(990,965),(1060,1015),(1110,1060),(1145,1115),(1165,1170)],
    'cairo': [(320,380),(325,500),(330,575),(380,650),(470,725),(520,800),(540,870),(590,930),(620,1000),(660,1050),(690,1100),(730,1145)],
    'alexandria': [(110,770),(210,850),(280,925),(370,1000),(430,1060),(490,1130),(510,1180),(600,1240)]
}
NAMES = list(ROUGH)
SIZE, SPAN = 1400, 22.
K = SIZE / 2 / SPAN
KM = 252.1 * np.pi / 180


def place(p):                       # pixels -> latitude, longitude east
    x, y = (p[..., 0] - SIZE / 2) / K, (SIZE / 2 - p[..., 1]) / K
    return np.hypot(x, y) - 90, np.degrees(np.arctan2(x, y))


def pixel(lat, lon):
    r, a = (90 + lat) * K, np.radians(lon)
    return np.array([SIZE / 2 + r * np.sin(a), SIZE / 2 - r * np.cos(a)])


def trace(grey, line):
    p = np.array(line, float)
    s = np.r_[0, np.cumsum(np.hypot(*np.diff(p, axis=0).T))]
    m = int(s[-1] // 6)
    q = np.stack([np.interp(np.linspace(0, s[-1], m), s, p[:, i]) for i in (0, 1)], 1)
    t = np.gradient(q, axis=0)
    t /= np.hypot(*t.T)[:, None]
    across, off = np.stack([-t[:, 1], t[:, 0]], 1), np.arange(-14, 14.1, 1.)
    lat, lon = place(q[:, None] + across[:, None] * off[None, :, None])
    h, w = grey.shape
    seen = map_coordinates(grey, [(90 - lat) / 180 * h - .5, ((lon + 180) / 360 * w - .5) % w], order=1, mode='grid-wrap')
    cost = gaussian_filter(seen, (1.2, .8)) / 40 + (off / 14) ** 2 * .6
    best, back = cost[0].copy(), []
    for i in range(1, m):
        way = best[None] + (off[:, None] - off[None]) ** 2 * .10
        back.append(way.argmin(1))
        best = way.min(1) + cost[i]
    k = int(best.argmin())
    path = [k]
    for b in back[::-1]:
        k = int(b[k])
        path.append(k)
    f = q + across * off[path[::-1]][:, None]
    return np.stack([gaussian_filter(f[:, i], 1.2) for i in (0, 1)], 1)[::3]


def nearest(p, line):
    a, v = line[:-1], np.diff(line, axis=0)
    k = np.clip(((p - a) * v).sum(1) / (v * v).sum(1), 0, 1)
    return float(np.hypot(*(p - a - v * k[:, None]).T).min()) / K * KM


def rows(items, n):
    return ',\n    '.join(','.join(items[i:i + n]) for i in range(0, len(items), n))


def main():
    Image.MAX_IMAGE_PIXELS = None
    grey = np.asarray(Image.open(ROOT / 'examples/solar/enceladus/globe/color.jpg').convert('L')).astype('f4')
    grey = gaussian_filter(grey, (.7, 0))
    lines = {n: trace(grey, p) for n, p in ROUGH.items()}
    jets, moved = [], []
    for row in TABLE.replace('\n', '|').split('|'):
        if not row.strip():
            continue
        number, south, west, tilt, azimuth = row.split()
        lat, lon = -float(south), (180 - float(west) + TURN) % 360 - 180
        away = {n: nearest(pixel(lat, lon), q) for n, q in lines.items()}
        near = min(away, key=away.get)
        if away[near] < 8.5:
            moved.append(away[near])
        jets.append('{%.2ff,%.2ff,%s,%s,%d}' % (lat, lon, tilt, azimuth, NAMES.index(near) if away[near] < 8.5 else -1))
    points, start = [], [0]
    for q in lines.values():
        points += ['{%.2ff,%.2ff}' % tuple(map(float, place(p))) for p in q]
        start.append(len(points))
    text = f'''#pragma once
// Written by tools/world/plumes.py: do not edit by hand.
// kJets: the 100 geysers of Enceladus, table 2 of Porco, DiNino, Nimmo 2014 (doi:10.1088/0004-6256/148/3/45), turned by 3.5 degrees
// from Voyager's longitudes to those of the IAU: latitude, longitude east, tilt from the vertical and its azimuth, degrees; the stripe
// of kCracks a geyser stands on, -1: at its own place.
// kCracks: the tiger stripes as they lie on the picture the viewer shows. Picture and table disagree by up to {max(moved):.1f} km,
// {np.mean(moved):.1f} km on the average, so {len(moved)} geysers are moved to the nearest place of their stripe.
namespace genesis::planet {{
struct JetPlace {{ float lat, lon, tilt, azimuth; signed char crack; }};
struct CrackPoint {{ float lat, lon; }};
inline constexpr JetPlace kJets[]={{
    {rows(jets, 5)}}};
inline constexpr CrackPoint kCracks[]={{      // {', '.join(NAMES)}
    {rows(points, 8)}}};
inline constexpr int kCrackFrom[]={{{','.join(map(str, start))}}};
}} // namespace genesis::planet
'''
    (ROOT / 'examples/planet/PlumeTables.h').write_text(text)
    print(len(jets), 'geysers,', len(moved), 'moved by', round(float(np.mean(moved)), 2), 'km, at most', round(max(moved), 2))
    if len(sys.argv) > 1:
        y, x = np.mgrid[0:SIZE, 0:SIZE]
        lat, lon = place(np.stack([x, y], -1).astype(float))
        h, w = grey.shape
        im = Image.fromarray(grey[np.clip((90 - lat) / 180 * h, 0, h - 1).astype(int), ((lon + 180) / 360 * w).astype(int) % w].clip(0, 255).astype('u1')).convert('RGB')
        d = ImageDraw.Draw(im)
        for q in lines.values():
            d.line([tuple(p) for p in q], fill=(0, 255, 120))
        for j in jets:
            a = j.replace('f', '').strip('{}').split(',')
            cx, cy = pixel(float(a[0]), float(a[1]))
            d.ellipse([cx - 4, cy - 4, cx + 4, cy + 4], outline=(255, 60, 0) if a[4] != '-1' else (0, 160, 255))
        im.save(sys.argv[1])


if __name__ == '__main__':
    main()
