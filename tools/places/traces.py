#!/usr/bin/env python3
"""Writes examples/world/traces.txt: searched areas, strips and finds of the places of examples/places (format: Trace in examples/world/Traces.h).

  python3 tools/places/traces.py MAP CAIB
  python3 tools/places/traces.py              only the accidents on land, the rest stays

MAP   a clone of github.com/lilani-dk/mh370-open-search-map: the sonar coverage of 2014-2017 is of the Governments of Australia, Malaysia and China
      (Geoscience Australia), the one of 2018 is traced from Malaysia's updates, the 7th arc is worked out from the satellite's delays; all CC BY 4.0.
      Its layers of 2025 and later follow ships by AIS under other terms and are not taken.
CAIB  volume 1 of the Columbia Accident Investigation Board report, PDF: figure 2.7-1, the map of all found debris. Public domain.
accidents.json: the reserve on the trace of Kyshtym from OpenStreetMap (ODbL); the shore of the Aral Sea in 1960 as the line of 53 m above the sea in the
      open Terrain Tiles, zoom 8: the sheet within it has 66,600 km2, the sea of 1960 had 68,000.
Challenger's splashes are the radar tables of appendix O of the Rogers Commission report (encl. 2 and 3), typed in below.
Needs shapely, numpy, pillow, pdfimages.
"""
import json, os, subprocess, sys, tempfile
import numpy as np
from PIL import Image
from shapely.geometry import shape
from shapely.ops import unary_union

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../examples/world/traces.txt')

# Radar, degrees, minutes, seconds north and west (WGS 72). Seconds after launch of the splash are in the report.
BOOSTER = ['28 49 10 79 52 29']                                                                  # A = R: the right-hand solid rocket booster
CHUTES = ['28 38 54 80 02 11', '28 36 01 79 55 00']                                              # F, G
PIECES = ['28 38 23 80 16 58', '28 40 12 80 07 28', '28 39 01 80 16 44', '28 30 16 79 33 35', '28 42 59 79 59 08', '28 38 58 80 16 33',    # B, C, D, H, I, K
          '28 43 41.9 80 04 26.9', '28 41 25.8 80 07 23.2', '28 42 19.1 80 06 32.4', '28 36 09 80 16 18.2',                                # RA to RD
          '28 46 09 80 02 29', '28 45 38 79 56 57', '28 43 02 79 53 10', '28 52 24 79 56 27', '28 51 42 80 04 27', '28 49 10 79 58 25',    # FAA 2 to 7
          '28 49 22 80 00 31', '28 47 26 80 04 35', '28 47 51 80 01 01', '28 45 59 80 01 28', '28 42 18 79 59 10', '28 41 53 79 57 21',    # FAA 8 to 18
          '28 40 40 79 59 13', '28 37 54 80 03 26', '28 37 15 79 57 11', '28 36 57 80 01 02', '28 46 06 80 00 21']
# Towns on the Columbia map: pixels of the figure at three times its size, latitude, longitude. The fit misses them by 4 km at most.
TOWNS = [(455, 295, 32.78, -96.80), (746, 952, 29.76, -95.37), (1097, 374, 32.51, -93.75), (767, 397, 32.35, -95.30), (885, 367, 32.50, -94.74), (370, 570, 31.55, -97.15),
         (1018, 883, 30.08, -94.13), (1215, 857, 30.22, -93.21), (1034, 166, 33.44, -94.06), (80, 65, 33.91, -98.49)]


def angles(text):
    a, b, c, d, e, f = map(float, text.split()); return -(d + e / 60 + f / 3600), a + b / 60 + c / 3600


def flat(points, digits=3): return ' '.join(f'{x:.{digits}f} {y:.{digits}f}' for x, y in points)


def mh370(clone):
    def features(name): return json.load(open(os.path.join(clone, 'layers', name + '.geojson')))['features']
    def rings(shape_, channel):
        s = shape_.buffer(.02).buffer(-.02).simplify(.012)
        for p in getattr(s, 'geoms', [s]):
            if p.area > .003:
                yield from (f'mh370 area {channel} ' + flat(r.coords[:-1]) for r in [p.exterior, *(i for i in p.interiors if i.length > .3)])
    first = unary_union([shape(f['geometry']).buffer(0) for f in features('atsb-2014-2017-all-coverage')])
    second = unary_union([shape(f['geometry']).buffer(0) for f in features('oi-2018-coverage-traced') if f['properties']['kind'] == 'covered'])
    zone = shape(features('oi-2025-zone')[0]['geometry']); arc = features('arc7')[0]['geometry']['coordinates']
    yield 'mh370 colour 0 .10 .42 .85 .42'; yield 'mh370 colour 1 .05 .62 .50 .36'; yield 'mh370 colour 2 1 .93 .75 0'; yield 'mh370 colour 3 1 .62 .10 0'
    yield from rings(first, 0); yield from rings(second, 1); yield from rings(zone, 2)
    yield 'mh370 line 3 ' + flat([p[:2] for p in arc if -41 < p[1] < -24][::6])
    sure, likely = {}, {}
    for f in features('debris'):
        p = f['properties']
        if p['kind'] == 'debris': (sure if p['classification'].startswith('Confirmed') else likely)[tuple(f['geometry']['coordinates'])] = 1
    yield 'mh370 dots 5 .95 .95 .95 ' + flat(p for p in likely if p not in sure); yield 'mh370 dots 7 1 .50 .08 ' + flat(sure)


def columbia(pdf):
    with tempfile.TemporaryDirectory() as d:
        subprocess.run(['pdfimages', '-f', '45', '-l', '45', '-j', pdf, d + '/m'], check=True); a = np.asarray(Image.open(d + '/m-000.jpg').convert('RGB')).astype(int)
    t = np.array(TOWNS); x, y = t[:, 0] / 1000, t[:, 1] / 1000; base = lambda x, y: np.stack([np.ones_like(x), x, y, x * y, x * x], -1)
    lat = np.linalg.lstsq(base(x, y), t[:, 2], rcond=None)[0]; lon = np.linalg.lstsq(base(x, y)[:, :4], t[:, 3], rcond=None)[0]
    def place(x, y): b = base(np.asarray(x) / 1000., np.asarray(y) / 1000.); return np.stack([b[..., :4] @ lon, b @ lat], -1)
    v, u = np.nonzero(a.max(2) < 120); x, y = u * 3 + 1.5, v * 3 + 1.5; keep = (x > 280) & (x < 1255) & (abs(y - (345 + (x - 280) * .326)) < 150) & ~((x > 420) & (x < 540) & (y > 230) & (y < 340))
    ends = place([200., 515, 1112, 1268], [327., 432, 630, 687]); along = ends[-1] - ends[0]; k = np.cos(np.radians(31.9)); n = np.array([-along[1] / k, along[0] * k]); n /= np.hypot(n[0] * k, n[1])
    def strip(miles): w = n * miles * 1.609 / 111.2; return flat([*(ends + w), *(ends - w)[::-1]])
    yield 'columbia colour 0 .80 .58 .30 .16'; yield 'columbia colour 1 .95 .62 .20 .22'
    yield 'columbia area 0 ' + strip(5); yield 'columbia area 1 ' + strip(2)          # searched from the air and on foot, miles from the ground track
    yield 'columbia dots 0 1 .93 .80 ' + flat(place(x[keep], y[keep]))


def challenger():
    yield 'challenger dots 5 .95 .95 .95 ' + flat(map(angles, PIECES), 4); yield 'challenger dots 5 .25 .65 1 ' + flat(map(angles, CHUTES), 4); yield 'challenger dots 7 1 .50 .08 ' + flat(map(angles, BOOSTER), 4)


def accidents():
    """Zones round accidents, metres from the place; what they mean is said in the notes of the cards."""
    def ring(lat, lon, km, n=96): t = np.arange(n) * 2 * np.pi / n; return flat(zip(lon + km / 111.32 / np.cos(np.radians(lat)) * np.sin(t), lat + km / 111.2 * np.cos(t)), 4)
    data = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'accidents.json')))
    yield 'chernobyl colour 0 1 .55 .16 .10'; yield 'chernobyl area 0 ' + ring(51.38972, 30.09917, 30)
    yield 'fukushima colour 0 1 .55 .16 .10'; yield 'fukushima area 0 ' + ring(37.4214, 141.0325, 20)
    yield 'kyshtym colour 0 1 .55 .16 .20'; yield 'kyshtym area 0 ' + flat(data['kyshtym'], 4)
    yield 'halifax colour 0 .95 .62 .20 .10'; yield 'halifax colour 1 1 .30 .10 .20'; yield 'halifax area 0 ' + ring(44.6682, -63.5912, 2.6); yield 'halifax area 1 ' + ring(44.6682, -63.5912, .8)
    yield 'aral colour 0 .20 .60 .95 .14'; yield from ('aral area 0 ' + flat(r) for r in data['aral'])


if __name__ == '__main__':
    if len(sys.argv) == 1:
        new = [*accidents()]; mine = {l.split()[0] for l in new}; old = [l for l in open(OUT).read().splitlines() if l.split()[0] not in mine]; open(OUT, 'w').write('\n'.join(old + new) + '\n'); sys.exit()
    if len(sys.argv) != 3: sys.exit(__doc__)
    lines = ['# Written by tools/places/traces.py. Sources and terms: docs/places.md', *mh370(sys.argv[1]), *challenger(), *columbia(sys.argv[2]), *accidents()]
    open(OUT, 'w').write('\n'.join(lines) + '\n'); print(len(lines), 'lines,', os.path.getsize(OUT), 'bytes')
