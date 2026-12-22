#!/usr/bin/env python3
"""Lines and dots on the map for the volcanoes and craters on land: replaces the rows of its places in examples/world/traces.txt.

  python3 tools/places/land/traces.py YUCATAN

YUCATAN  tiles x-y of the theme `base` of Overture Maps, zoom 12, between 90.55 and 88.35 W, 20.3 and 21.45 N (ODbL, contributors of OpenStreetMap).
Sources and what is a sketch: docs/land-places.md.
"""
import glob, math, os, sys
import mvt

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../../examples/world/traces.txt')
NORTH = 6371000 * math.pi / 180

# Krakatau before 27 August 1883, metres from 6.125 S, 105.430 E. South: the shore of today's Rakata. North: a sketch after descriptions, 9 km by 5.
KRAKATAU = [(-1200, -1750), (-1250, -2500), (-1300, -3150), (-800, -3650), (-300, -4150), (500, -4450), (1400, -4500), (2100, -4620), (2500, -4450), (2650, -3950), (3200, -3700), (3450, -3000),
            (3750, -2600), (3400, -2100), (3250, -1500), (2950, -1000), (2500, -100), (1950, 1000), (1450, 2300), (900, 3500), (100, 4250), (-700, 4400), (-1500, 4000), (-2050, 3000), (-2200, 1900), (-2000, 600), (-1600, -700)]
# The fall over Chelyabinsk, longitude and latitude under the body: CBET 3423, heights 91.8, 41.0, 31.7 (the main flare), 25.8, 21.1 and 14.9 km; then the hole in the ice.
FALL = [(64.266, 54.508), (61.913, 54.788), (61.455, 54.836), (61.159, 54.867), (60.920, 54.891), (60.606, 54.922), (60.32087, 54.95966)]
CHICXULUB = (21.3, -89.53, 64, 96)                      # middle, and between which kilometres from it a pool counts to the ring; the ring is 165 km wide


def flat(points, digits=4): return ' '.join(f'{x:.{digits}f} {y:.{digits}f}' for x, y in points)
def ground(lat, lon, points): return [(lon + x / NORTH / math.cos(math.radians(lat)), lat + y / NORTH) for x, y in points]
def ramp(a, b, v): t = min(max((v - a) / (b - a), 0), 1); return t * t * (3 - 2 * t)
def polar(bearing, r): return r * math.sin(math.radians(bearing)), r * math.cos(math.radians(bearing))


def tunguska(bearing):
    """The same form as felled::tunguska in examples/planet/Felled.h."""
    p = abs(math.remainder(bearing - 115, 360)); s = sum(math.exp(-((p - 74 * w) / 34) ** 2) for w in (-1, 1))
    return 17600 + 21600 * min(s, 1) - 5200 * math.exp(-p * p / 500) + 3000 * ramp(120, 180, p)


def pools(folder):
    """Middles of the natural pools of the ring, each once although a tile may cut it."""
    la, lo, near, far = CHICXULUB; found = {}
    for f in sorted(glob.glob(os.path.join(folder, '*-*'))):
        if os.path.getsize(f) < 20: continue
        x, y = map(int, os.path.basename(f).split('-'))
        for layer, kind, p, rings in mvt.tile(f, 12, x, y):
            if layer != 'water' or p.get('class') not in ('water', 'pond', 'lake', 'spring'): continue
            q = [k for r in rings for k in r]
            if not q: continue
            a, o = sum(k[0] for k in q) / len(q), sum(k[1] for k in q) / len(q); r = math.hypot((a - la) * 111.2, (o - lo) * 111.2 * math.cos(math.radians(la)))
            if near < r < far and a < 21.33: found[round(o * 250), round(a * 250)] = (o, a)
    return sorted(found.values())


def rows(folder):
    yield 'krakatoa colour 0 1 .55 .25 .20'; yield 'krakatoa area 0 ' + flat(ground(-6.125, 105.430, KRAKATAU))
    yield 'helens colour 0 1 .62 .25 .16'
    fan = [polar(8 + a, 23500 - 9000 * ramp(20, 95, abs(a))) for a in range(-90, 91, 6)]; yield 'helens area 0 ' + flat(ground(46.1995, -122.1880, fan + [polar(98, 6500), (0, 0), polar(-82, 6500)]))
    yield 'tunguska colour 0 1 .72 .30 .18'; yield 'tunguska area 0 ' + flat(ground(60.886, 101.894, [polar(b, tunguska(b)) for b in range(0, 360, 5)]))
    yield 'chelyabinsk colour 1 1 .80 .45 0'; yield 'chelyabinsk line 1 ' + flat(FALL); yield 'chelyabinsk dots 8 1 .50 .08 ' + flat([FALL[2]]); yield 'chelyabinsk dots 6 .95 .95 .95 ' + flat(FALL[-1:])
    yield 'chicxulub dots 3 .35 .85 1 ' + flat(pools(folder), 3)


if __name__ == '__main__':
    if len(sys.argv) != 2: sys.exit(__doc__)
    mine = list(rows(sys.argv[1])); names = {r.split()[0] for r in mine}; kept = [r for r in open(OUT).read().splitlines() if r.split()[0] not in names]
    open(OUT, 'w').write('\n'.join(kept + mine) + '\n'); print(len(mine), 'rows,', os.path.getsize(OUT), 'bytes')
