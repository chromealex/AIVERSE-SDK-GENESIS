"""Takes the plan of the ruins of Pompeii out of tiles of Overture Maps (ODbL, OpenStreetMap contributors) and the lie of its ground out of the open
Terrain Tiles, and writes them small:  plan.py TILES DEM

    pompeii.json                        walls, houses, streets, trees, all in metres east and north of PLACE
    ../../../examples/planet/PompeiiGround.inc   heights of a net of STEP metres, which the viewer smooths by a cubic B-spline (Patches.h)

TILES: files buildings-X-Y, transportation-X-Y (zoom 14) and base-X-Y (zoom 13); DEM: 13-X-Y.png of the terrarium set.
"""
import json
import math
import pathlib
import sys

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter, map_coordinates

import mvt

HERE = pathlib.Path(__file__).resolve().parent
PLACE = (40.7497, 14.4848)
R = 6371000 * math.pi / 180
KX, KY = R * math.cos(math.radians(PLACE[0])), R
STEP, X0, Y0, NX, NY = 16., -720., -480., 116, 62
# What the ruins cover: here the viewer draws no houses, streets or gardens of the map. Drawn by hand round the excavations.
AROUND = [(-571, 295), (-537, 341), (-450, 349), (-375, 324), (-317, 266), (-283, 266), (-158, 349), (-37, 412), (58, 295), (217, 391), (292, 382), (338, 345), (392, 345), (392, 312), (342, 241), (350, 137), (379, 170), (458, 205), (567, 253), (650, 272), (758, 330), (800, 330), (875, 260), (950, 178), (937, 128), (892, 99), (945, 40), (950, 12), (880, -20), (700, -112), (655, -112), (645, -60), (540, 20), (480, -110), (342, -192), (233, -188), (83, -205), (17, -180), (-117, -200), (-133, -130), (-212, -138), (-233, -122), (-150, -38), (-200, 28), (-217, 128), (-292, 203), (-333, 220), (-408, 245), (-483, 262), (-558, 245)]


def metres(la, lo):
    return round((lo - PLACE[1]) * KX, 2), round((la - PLACE[0]) * KY, 2)


def main(tiles, dem):
    box = lambda g: any(-620 < a < 1010 and -240 < b < 420 for k in g for a, b in k)
    out = dict(walls=[], kerbs=[], houses=[], streets=[], trees=[], gardens=[]); seen = set()
    x14, y14 = (lambda lo: int((lo + 180) / 360 * 16384)), (lambda la: int((1 - math.asinh(math.tan(math.radians(la))) / math.pi) * 8192))
    cx, cy = x14(PLACE[1]), y14(PLACE[0])
    for theme, z, half in (('base', 13, 1), ('buildings', 14, 2), ('transportation', 14, 2)):
        mx, my = cx >> (14 - z), cy >> (14 - z)
        for x in range(mx - half, mx + half + 1):
            for y in range(my - half, my + half + 1):
                path = pathlib.Path(tiles) / f'{theme}-{x}-{y}'
                if not path.exists():
                    continue
                for layer, kind, p, rings in mvt.tile(path, z, x, y):
                    g = [[metres(*q) for q in k] for k in rings]; key = (layer, json.dumps(g))
                    if key in seen or not box(g):
                        continue
                    seen.add(key); c, name = p.get('class'), p.get('@name') or ''
                    if layer == 'infrastructure' and c == 'wall':
                        out['walls'] += [dict(line=k, name=name, closed=kind == 3) for k in g if len(k) > 1]
                    elif layer == 'infrastructure' and c == 'kerb':
                        out['kerbs'] += [k for k in g if len(k) > 1]
                    elif layer == 'building':
                        out['houses'].append(dict(rings=g, name=name, kind=c or ''))
                    elif layer == 'segment' and p.get('subtype') == 'road' and (c == 'pedestrian' or name.startswith(('Vicolo', 'Via '))) and not name.startswith(('Via Plinio', 'Via Villa')):
                        out['streets'] += [dict(line=k, name=name) for k in g if len(k) > 1]
                    elif layer == 'land' and c == 'tree':
                        out['trees'].append(g[0][0])
                    elif layer == 'land_use' and c in ('garden', 'vineyard', 'pedestrian', 'plaza'):
                        out['gardens'].append(dict(rings=g, name=name))
    (HERE / 'pompeii.json').write_text(json.dumps(out, ensure_ascii=False, separators=(',', ':')), encoding='utf-8'); print({k: len(v) for k, v in out.items()})
    # The ground: 14 m a pixel, bumps of houses and trees taken off.
    z = 13; n = 256 * 2 ** z; la = PLACE[0] + (Y0 + STEP * np.arange(NY)) / KY; lo = PLACE[1] + (X0 + STEP * np.arange(NX)) / KX
    px = (lo + 180) / 360 * n - .5; py = (1 - np.arcsinh(np.tan(np.radians(la))) / math.pi) / 2 * n - .5; a, b = int(px[0]) // 256 - 1, int(py[-1]) // 256 - 1; c, d = int(px[-1]) // 256 + 2, int(py[0]) // 256 + 2; big = np.zeros(((d - b) * 256, (c - a) * 256))
    for x in range(a, c):
        for y in range(b, d):
            q = np.asarray(Image.open(f'{dem}/13-{x}-{y}.png').convert('RGB'), float); big[(y - b) * 256:(y - b + 1) * 256, (x - a) * 256:(x - a + 1) * 256] = q[..., 0] * 256 + q[..., 1] + q[..., 2] / 256 - 32768
    s = gaussian_filter(big, 1.6); g = map_coordinates(s, np.meshgrid(py - 256 * b, px - 256 * a, indexing='ij'), order=1)
    X, Y = np.meshgrid(X0 + STEP * np.arange(NX), Y0 + STEP * np.arange(NY))
    # The arena of the amphitheatre lies six metres below the square.
    t = np.radians(ARENA[2]); u = (X - ARENA[0]) * np.cos(t) + (Y - ARENA[1]) * np.sin(t); v = -(X - ARENA[0]) * np.sin(t) + (Y - ARENA[1]) * np.cos(t); near = np.hypot(X - ARENA[0], Y - ARENA[1]) < 90; level = np.median(g[near]); far = np.clip((np.hypot(X - ARENA[0], Y - ARENA[1]) - 75) / 40, 0, 1); g = level * (1 - far) + g * far; g[np.hypot(u / 46, v / 30) < 1] = level - 6
    print('heights', g.min(), g.max(), 'square', level)
    rows = ',\n'.join(','.join(str(int(round(v * 100))) for v in r) for r in g)
    (HERE / '../../../examples/planet/PompeiiGround.inc').write_text(f'// tools/places/land/plan.py: centimetres above the sea, {NX} x {NY}, {STEP:.0f} m apart, from the south-west; Terrain Tiles (Mapzen, SRTM and others).\n{rows}\n')


ARENA = (869., 173., -62.)       # middle of the arena and the way its long axis goes, degrees from east

if __name__ == '__main__':
    main(*sys.argv[1:])
