"""What the open map knows of the gardens at the Eiffel Tower, thinned and sorted for examples/planet/places/Eiffel.h: plan.py TILES OUT.h"""
import math
import sys

from tiles import axis, east, read

inside = lambda p: (-100 < p[0] < 855 and abs(p[1]) < 131) or (-692 < p[0] < -392 and abs(p[1]) < 72)
MAP = list(read(sys.argv[1]))
dm = lambda p: tuple(round(v * 10) for v in east(*p))


def thin(r, e):
    """Douglas and Peucker."""
    if len(r) < 3:
        return r
    (x0, y0), (x1, y1) = r[0], r[-1]; l = math.hypot(x1 - x0, y1 - y0)
    d = [abs((x - x0) * (y1 - y0) - (y - y0) * (x1 - x0)) / l if l > 1e-6 else math.hypot(x - x0, y - y0) for x, y in r]; i = max(range(len(r)), key=d.__getitem__)
    return thin(r[:i + 1], e)[:-1] + thin(r[i:], e) if d[i] > e else [r[0], r[-1]]


def once(items, near):
    seen, out = {}, []
    for q in items:
        k = (round(q[0] / near), round(q[1] / near))
        if any((k[0] + i, k[1] + j) in seen and math.dist(q[:2], seen[k[0] + i, k[1] + j][:2]) < near for i in (-1, 0, 1) for j in (-1, 0, 1)):
            continue
        seen[k] = q; out.append(q)
    return out


points = lambda *c: once([p for _, _, q, t, r in MAP if t == 1 and q.get('class') in c for s in r for p in s if inside(p)], .8)
areas = {}
for _, layer, q, t, r in MAP:
    c = q.get('class')
    if t == 3 and layer in ('land_use', 'water') and c in ('grass', 'garden', 'flowerbed', 'pond', 'playground', 'pitch') and r and all(map(inside, r[0])):
        s = [thin(o, .25) for o in r if len(o) > 2]; key = (c, round(sum(p[0] for p in s[0]) / len(s[0])), round(sum(p[1] for p in s[0]) / len(s[0]))); size = abs(sum(p[0] * w[1] - w[0] * p[1] for p, w in zip(s[0], s[0][1:] + s[0][:1]))) / 2
        if key not in areas and size > 6:
            areas[key] = (c, size, s)
ways = {}
for _, _, q, t, r in MAP:
    c = q.get('class')
    if t == 2 and q.get('subtype') == 'road' and c in ('footway', 'path', 'pedestrian', 'service', 'cycleway', 'unknown'):
        for s in r:
            for part in [[]]:
                for p in s + [None]:
                    if p and inside(p) and p[0] > -100:
                        part.append(p)
                    else:
                        if len(part) > 1:
                            u = thin(part, .35); ways[(round(u[0][0]), round(u[0][1]), round(u[-1][0]), round(u[-1][1]))] = (c, u)
                        part = []
lines = {}
for _, _, q, t, r in MAP:
    if t == 2 and q.get('class') in ('hedge', 'fence', 'wall'):
        for s in r:
            if len(s) > 1 and all(map(inside, s)):
                u = thin(s, .3); lines[(round(u[0][0]), round(u[0][1]), round(u[-1][0]))] = (q['class'], u)

KINDS = ['grass', 'garden', 'flowerbed', 'pond', 'playground', 'pitch']
o = ['// Made by tools/places/paris/plan.py from Overture Maps 2026-12-16.0 (© OpenStreetMap contributors, Overture Maps Foundation, ODbL). Do not edit.', '// Decimetres to the east and to the north of the Eiffel Tower.', '#pragma once', '#include <cstdint>', 'namespace genesis::town::places::map {']


def table(name, rows, note):
    flat = [v for r in rows for v in r]; o.append(f'inline constexpr std::int16_t {name}[]={{      // {note}')
    for i in range(0, len(flat), 60):
        o.append(','.join(map(str, flat[i:i + 60])) + ',')
    o.append('};')


table('kAreas', [[KINDS.index(c), len(s)] + [v for r in s for v in [len(r)] + [w for p in r for w in dm(p)]] for c, _, s in sorted(areas.values(), key=lambda a: (KINDS.index(a[0]), -a[1]))], 'kind (' + ' '.join(KINDS) + '), rings, corners, places')
table('kWays', [[{'pedestrian': 1, 'service': 1}.get(c, 0), len(u)] + [w for p in u for w in dm(p)] for c, u in ways.values()], '1 broad 0 narrow, corners, places')
table('kLines', [[['hedge', 'fence', 'wall'].index(c), len(u)] + [w for p in u for w in dm(p)] for c, u in lines.values()], 'hedge fence wall, corners, places')
trees = points('tree'); table('kTrees', [dm(p) for p in trees], 'trees')
walk = [(p, w) for _, u in ways.values() for p, w in zip(u, u[1:])]


def look(p):
    """A bench looks at the nearest path, degrees from north."""
    best = (1e9, 0)
    for (x0, y0), (x1, y1) in walk:
        l = (x1 - x0) ** 2 + (y1 - y0) ** 2; t = max(0, min(1, ((p[0] - x0) * (x1 - x0) + (p[1] - y0) * (y1 - y0)) / max(l, 1e-9))); q = (x0 + t * (x1 - x0) - p[0], y0 + t * (y1 - y0) - p[1]); best = min(best, (math.hypot(*q), math.degrees(math.atan2(*east(*q)))))
    return round(best[1])


table('kBenches', [(*dm(p), look(p)) for p in points('bench')], 'benches and where they look, degrees')
table('kLamps', [dm(p) for p in points('street_lamp')], 'lamps'); table('kBins', [dm(p) for p in points('waste_basket')], 'baskets'); table('kShrubs', [dm(p) for p in points('shrub')], 'shrubs')
o.append('}'); open(sys.argv[2], 'w').write('\n'.join(o) + '\n')
print(len(areas), 'areas', len(ways), 'ways', len(lines), 'lines', len(trees), 'trees')
for _, layer, q, t, r in MAP:
    if t == 3 and layer == 'building' and r and all(map(inside, r[0])) and '-v' in sys.argv:
        print(q.get('class'), q.get('@name'), q.get('height'), [tuple(round(v, 1) for v in p) for p in thin(r[0], .4)][:9])
