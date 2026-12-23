"""The excavations of Pompeii as they stand today (docs/land-places.md).   pompeii.py OUT_FOLDER [details]   |   look with see.py

From the open map (pompeii.json): where the walls, streets, kerbs, tombs and roofed houses are, the outlines of theatres and amphitheatre. From books: the
sizes of the forum, its temple, the basilica, the amphitheatre. Drawn: heights of walls, plaster, rooms of the blocks the map leaves empty, how broken each column is.
"""
import json
import math
import pathlib
import zlib

import numpy as np
from lay import FLAT, HERE, LIFT, Frame, Ground, Lay, cross, lines, pieces, srgb
from plan import AROUND, KX, KY, NX, NY, PLACE, STEP, X0, Y0
from shapely import affinity
from shapely.geometry import LineString, MultiLineString, Point, Polygon, box
from shapely.ops import unary_union
from shapely.prepared import prep

MAP = json.loads((HERE / 'pompeii.json').read_text(encoding='utf-8')); CITY = Polygon(AROUND)
SEED = lambda *a: zlib.crc32(repr(a).encode())
# The forum: from its north-west corner, s across to the east, t along to the south.
F0, FT = np.array([-45., 26.7]), np.array([.389, -.921]) / math.hypot(.389, .921); FS = np.array([-FT[1], FT[0]])
at = lambda s, t: tuple(F0 + FS * s + FT * t)
strip = lambda s0, s1, t0, t1: Polygon([at(s0, t0), at(s0, t1), at(s1, t1), at(s1, t0)])
TURN = math.atan2(FT[1], FT[0])
FORUM = strip(-3.3, 47.5, 2, 141); TEMPLE = strip(12, 29, -6, 31)
BASILICA = np.array([(-64.2, -105.), (-1.2, -84.2), (8.7, -105.8), (-54.5, -131.7)])
APOLLO = Polygon([(-33, -24), (-9.5, -72), (-35, -84), (-57, -38)])
BIG = Polygon([(803, 95), (950, 95), (950, 255), (803, 255)])
THEATRE, ODEON = np.array([307., -98.]), np.array([356., -98.]); SLOPE = math.radians(-56)      # the way the seats look
SPECIAL = ('Anfiteatro', 'Teatro', 'Arco ', 'Arch of', 'Granai', 'Mensa')


def survey():
    """What stands where, once for all details."""
    walls = [LineString(w['line']) for w in MAP['walls'] if CITY.contains(Point(w['line'][len(w['line']) // 2])) and not (w['name'].startswith('Torre'))]
    houses = [(Polygon(h['rings'][0], [r for r in h['rings'][1:] if len(r) > 3]).buffer(0), h['name']) for h in MAP['houses'] if len(h['rings'][0]) > 3]; houses = [(p, n) for p, n in houses if p.area > 2 and CITY.contains(p.representative_point())]
    known = unary_union(walls).buffer(.25, cap_style=2); solid = unary_union([known] + [p for p, n in houses]); streets = [(LineString(s['line']), s['name']) for s in MAP['streets']]; streets = [(l, n) for l, n in streets if l.intersects(CITY) and l.length > 2]
    outer = MultiLineString([l for l, n in streets]).buffer(4.6, join_style=1); zone = outer.difference(solid.buffer(.05)).buffer(-.8).buffer(.8); zone = zone.difference(unary_union([FORUM, BIG, Point(*THEATRE).buffer(34), Point(*ODEON).buffer(20)])).intersection(CITY)
    main = ('Abbondanza', 'Stabiana', 'Fortuna', 'Mercurio', 'Vesuvio', 'Terme', 'Foro', 'Consolare', 'Nola', 'Marina'); road = unary_union([l.buffer(2.0 if any(m in n for m in main) else 1.25, join_style=1) for l, n in streets]).intersection(zone); walk = zone.difference(road.buffer(.03)).buffer(-.18).buffer(.18)
    # Rooms of the blocks the map leaves empty, inside the excavated part only.
    dug = unary_union([l.buffer(10) for l in walls] + [l.buffer(13) for l, n in streets] + [p.buffer(8) for p, n in houses]).buffer(8).buffer(-14).intersection(CITY); no = [FORUM.buffer(2), BIG, Point(*THEATRE).buffer(40), Point(*ODEON).buffer(24), APOLLO, Polygon(BASILICA).buffer(3), outer.buffer(.4), box(640, -160, 960, 80), Polygon([(690, 60), (850, 100), (800, 250), (690, 200)]), box(-620, 190, -250, 360), box(380, 180, 520, 420), box(-20, -240, 420, -128)]
    no += [Polygon(g['rings'][0]).buffer(0) for g in MAP['gardens'] if len(g['rings'][0]) > 3]; free = dug.difference(unary_union(no)); rooms = []
    for i, block in enumerate(pieces(free.buffer(-1.).buffer(1.))):
        if block.area < 60:
            continue
        r = np.random.default_rng(SEED('block', round(block.centroid.x), round(block.centroid.y))); near = min(streets, key=lambda s: s[0].distance(block.centroid)); c = np.array(near[0].coords); d = c[-1] - c[0]; turn = math.atan2(d[1], d[0]); m = block.centroid; flat = affinity.rotate(block, -turn, m, use_radians=True); x0, y0, x1, y1 = flat.bounds; x = x0 + r.uniform(0, 5); mask = block.difference(solid.buffer(1.7)); own = []
        while x < x1:
            own.append(LineString([(x, y0), (x, y1)])); x += r.uniform(4.5, 11)
        xs = [l.coords[0][0] for l in own] or [x0]
        for a, b in zip(xs, xs[1:] + [x1]):
            y = y0 + r.uniform(0, 5)
            while y < y1:
                gap = r.uniform(.9, 2.2); e = r.uniform(.2, .8) * (b - a)
                if r.uniform() < .8:
                    own += [LineString([(a, y), (a + max(e - gap / 2, .1), y)]), LineString([(a + min(e + gap / 2, b - a - .1), y), (b, y)])]
                y += r.uniform(3.2, 7.5)
        inside = prep(mask)
        for l in own:
            for part in lines(affinity.rotate(l, turn, m, use_radians=True).intersection(mask)):
                k = max(1, int(part.length / 9)); s = np.linspace(0, part.length, k + 1)
                for u, v in zip(s, s[1:]):
                    if v - u > 1.2 and r.uniform() < .86:
                        p, q = part.interpolate(u), part.interpolate(v - (r.uniform(.9, 1.5) if r.uniform() < .5 else 0)); rooms.append(LineString([p, q]))
    del inside
    return walls, houses, streets, road, walk, rooms


def grown(L, plan):
    walls, houses, streets, road, walk, rooms = plan; lift = LIFT[L.detail]
    # Streets: slabs of lava between raised walks with a kerb of blocks.
    L.floor(road, lift, 'basalt', '#8f8c86', .2)
    if L.detail < 4:
        L.floor(walk, lift + (.24 if L.detail < 4 else 0), 'concrete', '#8e826c', .1, ('incertum', '#7d7870'), .05, 5)
    if L.detail < 2:
        edge = lines(unary_union([p.exterior for p in pieces(walk)]).intersection(road.buffer(.35))); n = 0
        for e in edge:
            s = 0.
            while s < e.length - .4 and L.detail == 0:
                r = np.random.default_rng(SEED('kerb', n)); w = r.uniform(.6, 1.25); a, b = e.interpolate(s), e.interpolate(min(s + w, e.length)); n += 1; s += w + .02
                L.stone((a.x + b.x) / 2, (a.y + b.y) / 2, 0, w, r.uniform(.3, .38), lift + .27 + r.uniform(-.015, .02), math.atan2(b.y - a.y, b.x - a.x), 'cast', ('#77736c', '#8a857b', '#6d6a66')[n % 3], n, 8, 7., False)
    # Stepping stones where streets meet.
    done = []
    for i, (a, _) in enumerate(streets):
        for b, _ in streets[i + 1:]:
            q = a.intersection(b)
            if q.is_empty or q.geom_type != 'Point' or L.detail > 2:
                continue
            for l in (a, b):
                for off in (-4.6, 4.6):
                    s = l.project(q) + off
                    if not 1 < s < l.length - 1:
                        continue
                    p, e = l.interpolate(s), l.interpolate(s + .5); d = np.array([e.x - p.x, e.y - p.y]) / .5; m = np.array([p.x, p.y])
                    if any(np.hypot(*(m - o)) < 7 for o in done) or not road.contains(Point(m)):
                        continue
                    done.append(m); across = LineString([m - 3 * np.array([-d[1], d[0]]), m + 3 * np.array([-d[1], d[0]])]).intersection(road).length; k = max(1, int(round(across / 1.0)) - 1 if across > 2.4 else 1)
                    for j in range(k):
                        o = m + np.array([-d[1], d[0]]) * (j - (k - 1) / 2) * across / (k + .3); L.stone(*o, 0, .86, .46, lift + .25, math.atan2(d[1], d[0]), 'cast', '#77746e', SEED(i, off, j), 12, 2.6)
    # Walls.
    roads = prep(road.buffer(6))
    for i, l in enumerate(walls):
        p = np.array(l.coords)
        if L.detail == 4 and l.length < 8:
            continue
        if BIG.contains(l.centroid) or l.intersects(TEMPLE) or l.distance(Point(*THEATRE)) < 27 or (Polygon(BASILICA).buffer(1.5).contains(l.centroid)):
            continue
        r = np.random.default_rng(SEED('w', i)); front = roads.contains(l.centroid); L.wall(p, r.uniform(2.6, 4.6) if front else r.uniform(1.7, 3.5), .45 if front else .4, seed=SEED('wall', i), color=('#918a80', '#9a8f7e', '#867f78')[i % 3])
    for i, l in enumerate(rooms if L.detail < 3 else [l for l in rooms if l.length > 5] if L.detail == 3 else []):
        r = np.random.default_rng(SEED('r', i)); L.wall(np.array(l.coords), r.uniform(1.0, 3.0), .38, seed=SEED('room', i), color=('#918a80', '#9a8f7e', '#867f78')[i % 3], plaster=.25)
    for i, (p, name) in enumerate(houses):
        c = p.centroid
        if name.startswith(SPECIAL) or p.intersects(TEMPLE) or BIG.contains(c):
            continue
        r = np.random.default_rng(SEED('h', i)); tomb = 'omb' in name or (c.x > 655 and c.y < 40) or (c.x < -310 and c.y > 205)
        if tomb and p.area < 110:
            grave(L, p, r, i)
        elif p.area < 170 and not p.interiors:
            high = r.uniform(3., 4.8); L.wall(np.array(p.exterior.coords), high, .42, seed=SEED('house', i), ragged=.03, plaster=.45, color='#978d7e'); L.roof(p, high * 1.13, seed_turn(r), lean=p.area < 45)
        else:
            shell(L, p, r, i)
    forum(L); basilica(L); apollo(L); theatre(L, THEATRE, 31., 9., 22, True); theatre(L, ODEON, 17., 5.5, 14, False); arena(L)
    for h in MAP['houses']:
        if h['name'].startswith(('Granai', 'Mensa')):
            p = Polygon(h['rings'][0]); L.wall(np.array(p.exterior.coords), 3.6, .5, seed=3, color='#978d7e'); L.roof(p, 4.6, lean=False)


def seed_turn(r):
    return r.uniform(.22, .3)


def shell(L, p, r, i):
    """A great house: walls all round, a grid of rooms, some of them under a modern roof, courts open."""
    L.wall(np.array(p.exterior.coords), r.uniform(3.4, 4.6), .46, seed=SEED('shell', i), ragged=.2, plaster=.4)
    for h in p.interiors:
        L.wall(np.array(h.coords), 1.1, .4, seed=SEED('court', i), ragged=.1, quoins=False)
        ring = np.array(h.coords); q = h.length
        for s in np.arange(0, q, 2.9):
            a = LineString(ring).interpolate(s); L.column(a.x, a.y, .22, 3.1, 'plaster', '#cbbd9f' if int(s) % 3 else '#a8604c', whole=r.uniform() < .7, seed=int(s))
    rect = p.minimum_rotated_rectangle; c = np.array(rect.exterior.coords); d = c[1] - c[0]; turn = math.atan2(d[1], d[0]); m = p.centroid; flat = affinity.rotate(p, -turn, m, use_radians=True); x0, y0, x1, y1 = flat.bounds; nx, ny = max(1, round((x1 - x0) / 7.5)), max(1, round((y1 - y0) / 7.5))
    for a in range(nx):
        for b in range(ny):
            cell = box(x0 + (x1 - x0) * a / nx, y0 + (y1 - y0) * b / ny, x0 + (x1 - x0) * (a + 1) / nx, y0 + (y1 - y0) * (b + 1) / ny).intersection(flat)
            for q in pieces(cell):
                if q.area < 9:
                    continue
                q = affinity.rotate(q, turn, m, use_radians=True); e = np.array(q.exterior.coords); high = r.uniform(3.2, 4.4); covered = r.uniform() < .5; k = len(e) - 1
                for j in range(k):
                    if j % 2 == 0 and np.hypot(*(e[j + 1] - e[j])) > 1.5:
                        g = r.uniform(.25, .6); v = e[j + 1] - e[j]; t = 1.1 / np.hypot(*v); L.wall([e[j], e[j] + v * max(g - t / 2, .05)], high if covered else high * .7, .36, seed=SEED(i, a, b, j), ragged=.05 if covered else .3, plaster=.5); L.wall([e[j] + v * min(g + t / 2, .95), e[j + 1]], high if covered else high * .7, .36, seed=SEED(i, a, b, j, 1), ragged=.05 if covered else .3, plaster=.5)
                if covered:
                    L.roof(q, high * 1.1 + .1, .24, lean=q.area < 40 or r.uniform() < .4)


def grave(L, p, r, i):
    """The tombs along the roads: a base of tuff, on it an altar, a drum or a small front with columns."""
    rect = np.array(p.minimum_rotated_rectangle.exterior.coords)[:4]; m = rect.mean(0); q = m + (rect - m) * .94; B = L.at(*m); area = cross(q[1] - q[0], q[2] - q[1]); q = q if area > 0 else q[::-1]; c = srgb(('#a89a82', '#9a8c74', '#b9ae99', '#8d8474')[i % 4]); h = r.uniform(1.5, 2.8); kind = r.integers(4); size = min(np.hypot(*(q[1] - q[0])), np.hypot(*(q[2] - q[1])))
    B.prism(m + (q - m) * 1.06, 0, .35, 'ashlar', c); B.prism(q, .35, h, 'ashlar' if kind != 1 else 'incertum', c)
    if L.fine(.2):
        B.moulding(q, [(0, h - .25), (.08, h - .2), (.16, h - .06), (.16, h), (-.05, h)], 'ashlar', c)
    if size < 2.2 or kind == 0:
        return
    s = m + (q - m) * .62
    if kind == 1:
        B.lathe(m, [(size * .36, h), (size * .36, h + 1.9), (size * .4, h + 2.), (size * .4, h + 2.2), (.02, h + 2.35)], B.round(28, 8), 'plaster', srgb('#c4b9a4'))
    elif kind == 2:
        B.prism(s, h, h + 1.5, 'ashlar', srgb('#c9c0ae'))
        if L.fine(.2):
            B.moulding(s, [(0, h + 1.5), (.12, h + 1.58), (.12, h + 1.72), (-.1, h + 1.78)], 'ashlar', srgb('#c9c0ae'))
    else:
        for k in s:
            L.column(*k, .16, 2.4, 'plaster', '#c9c0ae', 'corinth', r.uniform() < .75, seed=int(k[0] * 7), z=h)


def turned(x, y, z=0.):
    """A frame that lies flat, its x along the forum."""
    return Frame((x, y, z), (*FT, 0), (*FS, 0), (0, 0, 1))


def block(L, s0, s1, t0, t1, z0, z1, stuff, color, top=None):
    q = [at(s0, t0), at(s0, t1), at(s1, t1), at(s1, t0)]; B = L.at(*np.mean(q, 0)); q = q if cross(np.subtract(q[1], q[0]), np.subtract(q[2], q[1])) > 0 else q[::-1]; B.prism(q, z0, z1, stuff, srgb(color), top is None)
    if top:
        B.face(Frame((0, 0, z1), (1, 0, 0), (0, 1, 0)), q, (), 0, top[0], srgb(top[1]))


def forum(L):
    d = L.detail; lift = LIFT[d]; r = np.random.default_rng(79)
    # Travertine: whole slabs in places, elsewhere bare earth where they were carried away after the eruption.
    L.floor(strip(4.6, 39.4, 31, 134), lift, 'concrete', '#968a73', .1, spread=.05)
    if d < 3:
        for i in range(56):
            for j in range(26):
                s, t = 5 + j * 1.32, 32 + i * 1.82; keep = math.sin(i * .31) + math.sin(j * .43 + i * .12) + r.normal(0, .5)
                if keep > .15:
                    x, y = at(s + .65, t + .9); f = turned(x, y); w, l = .885, .64; c = np.array(srgb('#c9c2b0')) * math.exp(r.normal(0, .09)); z = lift + .035 + r.uniform(0, .012); L.at(x, y).face(Frame((x, y, z), f.x, -f.y if np.dot(np.cross(f.x, f.y), (0, 0, 1)) < 0 else f.y), [(-w, -l), (w, -l), (w, l), (-w, l)], (), 0, 'plaster', c, (i * 1.7, j * 1.3), .7)
                    if d == 0:
                        g = Frame((x, y, z), f.x, -f.y if np.dot(np.cross(f.x, f.y), (0, 0, 1)) < 0 else f.y); L.at(x, y).sides(g, [(-w, -l), (w, -l), (w, l), (-w, l)], -.07, 0, 'plaster', c)
    # The walks under the colonnades, two steps up.
    for s0, s1, t0, t1 in ((-3, 3.4, 33, 138), (40.6, 47, 4, 138), (3.4, 40.6, 135.2, 141)):
        L.floor(strip(s0, s1, t0, t1), lift + .42, 'plaster', '#b5ab96', .3, ('ashlar', '#b9ae98'), .03)
    for s0, s1, t0, t1 in ((3.4, 3.8, 33, 135), (40.2, 40.6, 4, 135), (3.8, 40.2, 134.8, 135.2)):
        L.floor(strip(s0, s1, t0, t1), lift + .2, 'ashlar', '#b9ae98', .5, ('ashlar', '#b9ae98'))
    # Columns: few stand, most are stumps or bases; the south end was put up again with its beams and a second storey.
    z = lift + .42; tuff = '#a59a86'; white = '#cfc8b8'; put = lambda s, t, h, whole, k: L.column(*at(s, t), .37, h, 'plaster', tuff if k % 5 else white, 'doric', whole, k, 20 if whole else 0, z)
    beam = lambda s0, s1, t0, t1, z0, h, c=tuff: block(L, s0, s1, t0, t1, z0, z0 + h, 'ashlar', c)
    for k in range(29):
        t = 36 + k * 3.42
        if t > 133:
            break
        q = r.uniform(); stand = 12 < k < 17 or k in (4, 21, 22); put(2.9, t, 3.75 if stand else (r.uniform(.3, 1.6) if q < .75 else .12), stand, k)
    for k in range(37):
        t = 6 + k * 3.42
        if t > 133:
            break
        q = r.uniform(); stand = k < 7 or 26 < k < 30; put(41.1, t, 3.75 if stand else (r.uniform(.3, 1.8) if q < .75 else .12), stand, 50 + k)
    beam(2.5, 3.3, 36 + 12.6 * 3.42, 36 + 16.4 * 3.42, z + 3.75, .62); beam(40.7, 41.5, 5.6, 6 + 6.4 * 3.42, z + 3.75, .62, white); beam(40.7, 41.5, 6 + 26.7 * 3.42, 6 + 29.3 * 3.42, z + 3.75, .62)
    for k in range(12):
        s = 4.2 + k * 3.24; stand = k < 8
        put(s, 135.7, 3.75 if stand else r.uniform(.4, 1.5), stand, 100 + k); put(s, 139.2, 3.75 if k < 6 else r.uniform(.4, 1.2), k < 6, 120 + k)
        if k < 6:
            L.column(*at(s, 135.7), .25, 2.7, 'plaster', '#b3a88f', 'ionic', True, 140 + k, 0, z + 4.75)
    beam(3.8, 27.3, 135.3, 136.1, z + 3.75, .62); beam(3.8, 27.3, 135.25, 136.15, z + 4.37, .38, white); beam(3.8, 20.9, 138.85, 139.55, z + 3.75, .62); beam(3.9, 20.8, 135.4, 136., z + 7.45, .4)
    # Bases of statues and the platform of the speakers.
    for s, t, a, b, h in ((21, 121, 6.2, 5, 1.6), (12.5, 126, 3.4, 5, 1.5), (30.5, 126, 3.4, 5, 1.5), (21, 112, 2.6, 3.6, 1.4), (6.2, 70, 3.2, 6, 1.7), (6.2, 50, 1.6, 3, 1.3), (6.2, 60, 1.5, 2.9, 1.2), (6.2, 82, 1.6, 3, 1.4), (6.2, 95, 1.6, 2.9, 1.1), (37, 90, 1.5, 2.8, 1.2), (37, 104, 1.6, 2.8, 1.4)):
        block(L, s - a / 2, s + a / 2, t - b / 2, t + b / 2, 0, h, 'brick', '#a87b62', ('concrete', '#a79f90')); block(L, s - a / 2 - .12, s + a / 2 + .12, t - b / 2 - .12, t + b / 2 + .12, 0, .3, 'ashlar', '#bdb4a2')
    temple(L)
    for name, s, t, wide, deep, high, gap in (('Augustus', 7.2, 27, 6.4, 3.4, 5.6, 3.2), ('Honorary', 32.8, -9, 7.6, 4.2, 7.6, 3.9)):
        archway(L, s, t, wide, deep, high, gap)
    x, y = -51.7, 116.; k = Polygon([(x - 3.6, y - 1.6), (x + 3.6, y - 1.6), (x + 3.6, y + 1.6), (x - 3.6, y + 1.6)]); del k, x, y


def archway(L, s, t, wide, deep, high, gap):
    """A brick core that has lost its marble: two piers, a round head."""
    d = L.detail; x, y = at(s, t); f = Frame((x, y, 0), (*FS, 0), (0, 0, 1)); B = L.at(x, y); o = [(-wide / 2, 0), (-gap / 2, 0)]; n = B.round(18, 5); spring = high * .52; o += [(gap / 2 * math.cos(a), spring + gap / 2 * math.sin(a)) for a in np.linspace(math.pi, 0, n + 1)]; o += [(gap / 2, 0), (wide / 2, 0)]; r = np.random.default_rng(int(s * 10)); k = 14 if d < 2 else 3; o += [(wide / 2 - wide * i / k, high + r.normal(0, .14)) for i in range(k + 1)]
    B.face(f, o, (), deep / 2, 'brick', srgb('#a5745c')); B.sides(f, o, -deep / 2, deep / 2, 'brick', srgb('#a5745c')); g = Frame((x, y, 0), (*(-FS), 0), (0, 0, 1)); B.face(g, [(-a, b) for a, b in o[::-1]], (), deep / 2, 'brick', srgb('#a5745c'))
    for side in (-1, 1):
        block(L, s + side * (gap / 2 + (wide - gap) / 4) - (wide - gap) / 4 - .12, s + side * (gap / 2 + (wide - gap) / 4) + (wide - gap) / 4 + .12, t - deep / 2 - .12, t + deep / 2 + .12, 0, .55, 'ashlar', '#c2baa9')


def temple(L):
    """Of Jupiter: a podium three metres high, 17 by 37, stairs to the south, stumps of the porch and the walls of the cella."""
    d = L.detail; h = 3.; r = np.random.default_rng(62); c = '#a89c88'; block(L, 12, 29, -6, 25.5, 0, h, 'incertum', '#8f867a', ('plaster', '#b3a994')); block(L, 11.85, 29.15, -6.15, 25.65, h - .32, h + .02, 'ashlar', c, ('plaster', '#b3a994')); block(L, 11.8, 29.2, -6.2, 25.7, 0, .4, 'ashlar', c)
    # Two narrow flights beside the altar platform, then the broad one.
    n = 15 if d < 2 else 5
    for k in range(n):
        z = h * (k + 1) / n; t1 = 31.4 - 5.8 * k / n
        block(L, 13.4, 27.6, 25.5, t1 if z > 1.5 else t1, h * k / n, z, 'ashlar', '#aba18d')
    block(L, 17.8, 23.2, 28.4, 32.2, 0, 1.55, 'incertum', '#8f867a', ('plaster', '#b3a994'))
    for a in (12., 27.6):
        block(L, a, a + 1.4, 25.5, 31.2, 0, 1.9, 'incertum', '#8f867a', ('ashlar', c))
    porch = [(12.9 + i * 3.04, 24.6) for i in range(6)] + [(s, 24.6 - 3.6 * j) for s in (12.9, 28.1) for j in (1, 2, 3)]
    for i, (s, t) in enumerate(porch):
        whole = i in (0, 5, 6, 9, 10); L.column(*at(s, t), .53, 8.4 if whole else r.uniform(.6, 4.4), 'plaster', '#c4baa4', 'corinth', whole, i, 24 if whole else 0, h)
    for a, b, high in (((13.2, 11), (13.2, -5.2), 4.4), ((27.8, 11), (27.8, -5.2), 5.4), ((13.2, -5.2), (27.8, -5.2), 3.6), ((13.2, 11), (17.4, 11), 3.9), ((23.6, 11), (27.8, 11), 4.6)):
        L.wall([at(*a), at(*b)], high, .8, seed=SEED(a, b), foot=h, plaster=.7)
    for s in (15.4, 25.6):
        for k in range(8):
            whole = k in (0, 1); L.column(*at(s, 9 - k * 1.75), .24, 3.6 if whole else r.uniform(.3, 1.6), 'plaster', '#c4baa4', 'ionic', whole, 40 + k, 0, h)
    for k in range(3):
        block(L, 16.4 + k * 2.75, 18.9 + k * 2.75, -4.7, -1.9, h, h + 1.9, 'incertum', '#8f867a', ('concrete', '#a79f90'))


def basilica(L):
    """Twenty-eight brick columns broken at the height of a man, half columns in the walls, the tribunal at the end."""
    q = BASILICA; x = (q[1] - q[0]) / np.hypot(*(q[1] - q[0])); y = np.array([-x[1], x[0]]) * -1; o = q[0]; l, w = 65.5, 25.4; p = lambda a, b: tuple(o + x * a + y * b); r = np.random.default_rng(120); lift = LIFT[L.detail]
    L.floor(Polygon([p(0, 0), p(l, 0), p(l, w), p(0, w)]), lift, 'concrete', '#8e826c', .1, spread=.05)
    for a, b, h in (((0, 0), (l, 0), 5.6), ((0, w), (l, w), 5.0), ((0, 0), (0, w), 5.2)):
        L.wall([p(*a), p(*b)], h, .62, seed=SEED('basilica', a, b), ragged=.22, plaster=.8)
    for k in range(6):       # five doors to the forum between piers of tuff
        a = .6 + k * (w - 1.2) / 5; f = p(l, a); B = L.at(*f); s = .6; c = [np.array(f) + x * i * s + y * j * s for i, j in ((-1, -1), (1, -1), (1, 1), (-1, 1))]; c = c if cross(c[1] - c[0], c[2] - c[1]) > 0 else c[::-1]; B.prism(c, 0, (4.2, 2.6, 4.4, 4.3, 1.9, 4.6)[k], 'ashlar', srgb('#9c917d'))
    cols = [(9 + i * 4.36, b) for i in range(12) for b in (6.2, w - 6.2)] + [(9 + i * 47.96, b) for i in (0, 1) for b in (10.5, w - 10.5)]
    for i, (a, b) in enumerate(cols):
        h = r.uniform(1.2, 2.6); u = p(a, b); B = L.at(*u); n = 12 if L.detail < 2 else 6; g = B.round(48, 6)
        if L.detail == 0:       # built of bricks cut to twelve flutes
            t = np.linspace(0, 2 * math.pi, g + 1); wave = .55 * (1 - .06 * (1 - np.abs(np.sin(t * n / 2))) ** 2); top = h + r.uniform(-.12, .12, g + 1); top[-1] = top[0]; rows = [np.column_stack([u[0] + wave * np.cos(t), u[1] + wave * np.sin(t), np.full(g + 1, z)]) for z in (0, h * .5)] + [np.column_stack([u[0] + wave * np.cos(t), u[1] + wave * np.sin(t), top]), np.column_stack([u[0] + wave * .5 * np.cos(t), u[1] + wave * .5 * np.sin(t), top + r.normal(0, .05)]), np.column_stack([np.full(g + 1, u[0]), np.full(g + 1, u[1]), np.full(g + 1, h)])]; B.grid(np.stack(rows), np.stack([np.column_stack([t * .55, np.full(g + 1, z)]) for z in (0, h * .5, h, h + .3, h + .5)]), 'brick', srgb('#ab7d63'))
        else:
            B.lathe(u, [(.55, 0), (.55, h), (.01, h + .05)], g, 'brick', srgb('#ab7d63'))
        B.lathe(u, [(.78, 0), (.78, .18), (.62, .3)], B.round(24, 6), 'ashlar', srgb('#a89c88'))
    for i in range(13):
        for b in (.45, w - .45):
            u = p(4.6 + i * 4.36, b); whole = r.uniform() < .4; L.column(*u, .42, 5. if whole else r.uniform(1.5, 4), 'plaster', '#c9bfa8', 'ionic', whole, 300 + i, 0)
    # The tribunal: two metres up, six columns before it, a second row above.
    c = [np.array(p(a, b)) for a, b in ((1.2, 7.6), (6.4, 7.6), (6.4, w - 7.6), (1.2, w - 7.6))]; c = c if cross(c[1] - c[0], c[2] - c[1]) > 0 else c[::-1]; B = L.at(*c[0]); B.prism(c, 0, 1.95, 'incertum', srgb('#8f867a')); g = np.mean(c, 0); B.prism([g + (v - g) * 1.03 for v in c], 1.75, 2., 'ashlar', srgb('#b3a994'))
    for k in range(6):
        b = 8.2 + k * (w - 16.4) / 5; L.column(*p(6., b), .33, 4.5, 'plaster', '#cbc2ae', 'corinth', True, 330 + k, 18, 2.)
    m = [np.array(p(a, b)) for a, b in ((5.65, 7.8), (6.35, 7.8), (6.35, w - 7.8), (5.65, w - 7.8))]; m = m if cross(m[1] - m[0], m[2] - m[1]) > 0 else m[::-1]; B.prism(m, 6.5, 7.15, 'ashlar', srgb('#b9ae99'))
    for k in range(4):
        L.column(*p(6., 8.2 + (k + 1) * (w - 16.4) / 5), .24, 2.6, 'plaster', '#cbc2ae', 'corinth', k in (1, 2), 340 + k, 0, 7.15)
    L.wall([p(1.4, 7.8), p(1.4, w - 7.8)], 5.2, .5, seed=9, foot=2., plaster=.8)


def apollo(L):
    """The court of Apollo: a walk with columns, the podium and what was put up again of its porch, the altar."""
    q = np.array(APOLLO.exterior.coords)[:4]; m = q.mean(0); r = np.random.default_rng(6); lift = LIFT[L.detail]; L.floor(APOLLO, lift, 'concrete', '#8e826c', .1, spread=.05); inner = m + (q - m) * np.array([.78, .78]); ring = LineString(np.vstack([inner, inner[:1]])); n = 48; stand = set(range(3, 9)) | {20, 21, 22, 23, 30, 31, 44}
    for k in range(n):
        a = ring.interpolate(k / n, True); whole = k in stand; L.column(a.x, a.y, .34, 4.1 if whole else r.uniform(.25, 1.9), 'plaster', '#c6bba4' if k % 4 else '#b9a784', 'corinth' if whole else 'doric', whole, 400 + k, 18 if whole else 0, lift + .2)
    for a, b in ((3, 8), (20, 23)):
        u, v = ring.interpolate(a / n, True), ring.interpolate(b / n, True); d = np.array([v.x - u.x, v.y - u.y]); e = np.array([-d[1], d[0]]) / np.hypot(*d) * .33; u, v = np.array([u.x, u.y]) - d * .02, np.array([v.x, v.y]) + d * .02; c = [u - e, v - e, v + e, u + e]
        if LineString([u, v]).distance(ring.interpolate((a + b) / 2 / n, True)) < .5:
            L.at(*u).prism(c, lift + 4.3, lift + 4.95, 'ashlar', srgb('#aca08a'))
    cella = np.array([(-46.3, -41.), (-34.3, -35.6), (-25.2, -55.6), (-36.6, -61.)]); m = cella.mean(0); area = cross(cella[1] - cella[0], cella[2] - cella[1]); cella = cella if area > 0 else cella[::-1]; B = L.at(*m); B.prism(cella, 0, 2.2, 'incertum', srgb('#8f867a')); B.prism(m + (cella - m) * 1.02, 1.95, 2.25, 'ashlar', srgb('#b3a994'))
    down = FT; side = FS; front = m + down * 11.2
    for k in range(11 if L.detail < 2 else 4):
        n2 = 11 if L.detail < 2 else 4; t = 3.6 * (1 - k / n2); c = [front + side * a + down * b for a, b in ((-3.6, -1.2), (3.6, -1.2), (3.6, t), (-3.6, t))]; c = c if cross(c[1] - c[0], c[2] - c[1]) > 0 else c[::-1]; L.at(*front).prism(c, 2.2 * k / n2, 2.2 * (k + 1) / n2, 'ashlar', srgb('#aba18d'))
    for i in range(6):
        for j in (0, 1):
            whole = (i, j) in ((0, 0), (1, 0), (5, 0)); u = m + side * (i - 2.5) * 2.2 + down * (9.6 - j * 2.6); L.column(*u, .42, 6.2 if whole else r.uniform(.3, 1.5), 'plaster', '#c9bfa9', 'corinth', whole, 460 + i, 22 if whole else 0, 2.2)
    c = [m + side * a + down * b for a, b in ((-4.1, 3.5), (-4.1, -8.6), (4.1, -8.6), (4.1, 3.5))]
    for a, b in zip(c, c[1:]):
        L.wall([a, b], 2.6, .5, seed=SEED('cella', a[0]), foot=2.2, plaster=.6)
    c = [m + side * a + down * b for a, b in ((-1.4, 17.5), (1.4, 17.5), (1.4, 18.9), (-1.4, 18.9))]; c = c if cross(c[1] - c[0], c[2] - c[1]) > 0 else c[::-1]; L.at(*m).prism(c, 0, 1.35, 'ashlar', srgb('#c9c1b0'))


def theatre(L, o, R, inner, rows, horse):
    """Seats of tuff rising from the round floor, the wall of the stage opposite."""
    d = L.detail; r = np.random.default_rng(int(R)); n = max(8, int(64 * (1, .7, .4, .25, .2)[d])); half = math.pi / 2 + (.12 if horse else -.02); mid = SLOPE + math.pi; a = np.linspace(mid - half, mid + half, n + 1); rows = rows if d < 2 else (rows // 3 if d == 2 else 4); rise = (R - inner) * .42; prof = []
    for k in range(rows):
        q0, q1 = inner + (R - inner) * k / rows, inner + (R - inner) * (k + 1) / rows; z = rise * (k + 1) / rows; prof += [(q0, rise * k / rows if k else -.6), (q0, z)]
        if k == rows - 1:
            prof += [(q1, z)]
    prof += [(R, -1.)]; q = np.array(prof); s = np.concatenate([[0], np.cumsum(np.hypot(*np.diff(q, axis=0).T))]); c = np.cos(a), np.sin(a)
    tone = np.exp(r.normal(0, .06, (len(q), 1)) + np.interp(np.arange(n + 1), np.linspace(0, n, 14), r.normal(0, .1, 14))[None]); col = np.asarray(srgb('#a89c86'))[None, None] * tone[..., None]; P = np.stack([o[0] + q[:, :1] * c[0], o[1] + q[:, :1] * c[1], np.broadcast_to(q[:, 1:], (len(q), n + 1))], -1)[:, ::-1]; U = np.stack(np.broadcast_arrays((a * R * .7)[None], s[:, None]), -1); L.at(*o).grid(P, U, 'ashlar', col[:, ::-1], False, .4)
    e = np.array([math.cos(SLOPE), math.sin(SLOPE)]); w = np.array([-e[1], e[0]])      # e: to the stage
    L.floor(Point(*o).buffer(inner), LIFT[d], 'plaster', '#b0a68f', .4); c0 = o + e * (inner * .72)
    c = [c0 + w * a + e * b for a, b in ((-R * .62, 0), (R * .62, 0), (R * .62, 6), (-R * .62, 6))]; c = c if cross(c[1] - c[0], c[2] - c[1]) > 0 else c[::-1]; L.at(*o).prism(c, 0, 1.1, 'wood' if horse else 'incertum', srgb('#7d6a52'))
    for a0, a1 in ((-.66, -.38), (-.3, -.07), (.07, .3), (.38, .66)):
        L.wall([c0 + w * R * a0 + e * 6.6, c0 + w * R * a1 + e * 6.6], 4.4 if horse else 3.6, .9, 'brick', '#a87b62', seed=SEED(a0, R), plaster=.2)
    ring = [o + (R + .3) * np.array([math.cos(t), math.sin(t)]) for t in a[::max(1, 4 >> d)]]
    L.wall(ring, rise + 2.2, .7, seed=int(R), plaster=.2, quoins=False)


def arena(L):
    """The amphitheatre, 135 by 104 metres: arcades outside, a terrace, a gallery above, seats of tuff low down and grass higher up."""
    from plan import ARENA
    d = L.detail; x, y, turn = ARENA; turn = math.radians(turn); c, s = math.cos(turn), math.sin(turn); A, B_, a0, b0 = 67.5, 52., 33.3, 17.5; r = np.random.default_rng(80); N = 72
    def p(k, t, z=0.):       # k: 0 the edge of the arena, 1 the outer wall
        u, v = (a0 + (A - a0) * k) * math.cos(t), (b0 + (B_ - b0) * k) * math.sin(t); return np.array([x + u * c - v * s, y + u * s + v * c, z])
    grid = lambda ks, zs, ts, stuff, color, foot=0: strips(L, p, ks, zs, ts, stuff, color, r)
    ts = np.linspace(0, 2 * math.pi, N * (4 if d == 0 else 2 if d == 1 else 1) // (3 if d == 4 else 1) + 1); low = -6.
    grid([0, 0, .012], [low, low + 2.1, low + 2.1], ts, 'plaster', '#a99c86'); rows = 30 if d < 2 else 8 if d == 2 else 3; top = 4.8; ks, zs = [], []
    for i in range(rows):
        k0, k1 = .03 + .80 * i / rows, .03 + .80 * (i + 1) / rows; z = low + 1.2 + (top - low - 1.2) * (i + 1) / rows; ks += [k0, k0]; zs += [z - (top - low - 1.2) / rows, z]
    ks.append(.83); zs.append(top); cut = 2 * int(rows * .42) + 1
    grid(ks[:cut], zs[:cut], ts, 'ashlar', '#a3977f'); grid(ks[cut - 1:], zs[cut - 1:], ts, 'concrete', '#7f8052')
    grid([.83, .83, .845, .845], [top, 7.6, 7.6, top], ts, 'incertum', '#8f867a'); grid([.845, .985], [top, top], ts, 'concrete', '#8e826c')
    # The outer wall: deep blind arches between piers.
    for i in range(N):
        t0, t1 = 2 * math.pi * i / N, 2 * math.pi * (i + 1) / N; a, b = p(1, t0), p(1, t1); l = np.hypot(*(b - a)[:2]); f = Frame((a + b) / 2, (b - a) / l, (0, 0, 1)); B = L.at(*((a + b) / 2)[:2]); g = l * .36; h = 4.95; col = np.asarray(srgb('#938a7d')) * math.exp(r.normal(0, .06))
        if d > 2:
            B.quad(f(-l / 2, -1), f(l / 2, -1), f(l / 2, h), f(-l / 2, h), 'incertum', col); continue
        n = B.round(12, 4); o = [(-g, 0)] + [(g * math.cos(q), 2.3 + g * math.sin(q)) for q in np.linspace(math.pi, 0, n + 1)] + [(g, 0)]; face = [(-l / 2, 0)] + o + [(l / 2, 0), (l / 2, h), (-l / 2, h)]
        B.face(f, face, (), 0, 'incertum', col, (i * 1.3, 0)); B.sides(f, o[::-1], -2.2, 0, 'brick', srgb('#a5745c'), closed=False); B.face(f, o, (), -2.2, 'incertum', col * .9); B.box(f, -l / 2, l / 2, h, h + .32, -.45, .1, 'ashlar', srgb('#a99d88'), True)
        if d < 2:
            B.hood(f, [(1.14 * a_, 2.3 + (b_ - 2.3) * 1.14) for a_, b_ in o[1:-1]], o[1:-1], 0, .05, 'brick', srgb('#a5745c'))
    # The upper gallery, broken in places.
    for i in range(N // 2):
        if r.uniform() < .22:
            continue
        t0, t1 = 2 * math.pi * i / (N // 2), 2 * math.pi * (i + .8) / (N // 2); L.wall([p(.86, t0)[:2], p(.86, t1)[:2]], 2.9, .6, seed=900 + i, foot=top, plaster=.15)
    sand = Polygon([p(0, t)[:2] for t in np.linspace(0, 2 * math.pi, 60)[:-1]]); before = {k: len(B.p) for k, B in L.part.items()}; L.floor(sand, low + LIFT[d], 'concrete', '#b0a084', .1, spread=.03); del before
    # Two double stairs on the west side.
    for t in (math.radians(238), math.radians(302)):
        m = p(1, t); e = p(1, t + .01) - p(1, t - .01); e /= np.hypot(*e[:2]); w = np.array([e[1], -e[0], 0]); w = w if np.dot(w[:2], m[:2] - (x, y)) > 0 else -w; n = 26 if d < 2 else 6
        for side in (-1, 1):
            for k in range(n):
                f = k / n; q = [m + e * side * (1.2 + 12 * (1 - f)) + w * .05, m + e * side * (1.2 + 12 * (1 - f - 1 / n)) + w * .05]; q = [q[0], q[1], q[1] + w * 3., q[0] + w * 3.]; q = [v[:2] for v in q]; q = q if cross(q[1] - q[0], q[2] - q[1]) > 0 else q[::-1]; L.at(*m[:2]).prism(q, 0, 4.95 * (k + 1) / n, 'incertum', srgb('#968c7e'))
        q = [m + e * a + w * b for a, b in ((-1.2, 0), (1.2, 0), (1.2, 3.05), (-1.2, 3.05))]; q = [v[:2] for v in q]; q = q if cross(q[1] - q[0], q[2] - q[1]) > 0 else q[::-1]; L.at(*m[:2]).prism(q, 0, 4.95, 'incertum', srgb('#968c7e'))


def strips(L, p, ks, zs, ts, stuff, color, r):
    """Bands round the amphitheatre, each stretch in its own square."""
    m = len(ts) - 1; k = 8 if m >= 64 else 4; q = np.linspace(0, m, k * 2 + 1).round().astype(int); u = np.concatenate([[0], np.cumsum(np.hypot(np.diff(ks) * 34, np.diff(zs)))]); base = np.asarray(srgb(color)); tone = np.exp(np.interp(np.arange(m + 1), np.linspace(0, m, 40), np.concatenate([(w := r.normal(0, .09, 39)), w[:1]])))
    for a, b in zip(q, q[1:]):
        j = np.arange(a, b + 1)[::-1]; P = np.array([[p(k_, ts[i], z) for i in j] for k_, z in zip(ks, zs)]); U = np.array([[(-(ts[i]) * 48, v) for i in j] for v in u]); c = P[len(P) // 2, len(j) // 2]; L.at(*c[:2]).grid(P, U, stuff, np.broadcast_to(base * tone[j][None, :, None], (*P.shape[:2], 3)), False, .3)


GROUND = lambda: Ground(HERE / '../../../examples/planet/PompeiiGround.inc', X0, Y0, STEP, NX, NY)
