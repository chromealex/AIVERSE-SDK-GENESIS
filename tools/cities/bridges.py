"""Large bridges of the Earth out of Overture's infrastructure: OUT/bridges.bin, for examples/planet/Great.h. bridges.py OUT, after index.py
base/infrastructure. A bridge is an outline of the map; how it is built (suspension, arch, truss ...), what opens in it and where its piers and
pylons stand is what the map says of it, and a few famous ones that the map leaves open are written down in KNOWN.

"BRG1", 4097 x u32: where the block of every square of zoom 6 (row by row) begins, counted from the end of this table; then the blocks, each
deflated on its own. A bridge lies in the block of its middle: longitude and latitude (i32, degrees x 1e7), u16 bearing (65536 = 360 degrees),
u16 length and u16 width in decimetres, u8 scheme and u8 material as in BridgeTypes.h of the engine, u8 flags (1: the map or KNOWN says how it is
built; 2: the places that follow are pylons), u8 height of the pylons in units of 2 m (0: not known), u8 count, then the places of its piers
along it (u16, 65535 = its end). Little-endian."""
import math, os, pickle, struct, sys, time, zlib
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
import numpy as np, pyarrow.compute as pc, pyarrow.fs as fs, pyarrow.parquet as pq, shapely

S = fs.S3FileSystem(anonymous=True, region='us-west-2', connect_timeout=20, request_timeout=60)
BEAM, HAUNCHED, CANTILEVER, FRAME, HUNG, ARCH, TIED, TRUSS, CAGE, STAYED, SUSPENSION, COMBINED, BASCULE, LIFT, SWING, PONTOON = range(16)
STEEL, CAST, PRECAST, STONE, TIMBER = range(5)
WORDS = [('cable-stayed', STAYED), ('extradosed', STAYED), ('suspension', SUSPENSION), ('tied-arch', TIED), ('through_truss', CAGE), ('truss', TRUSS),
         ('arch', ARCH), ('humpback', ARCH), ('cantilever', CANTILEVER), ('floating', PONTOON), ('trestle', BEAM), ('box_girder', HAUNCHED), ('girder', HAUNCHED), ('beam', HAUNCHED)]
STUFF = [('stone', STONE), ('granite', STONE), ('brick', STONE), ('masonry', STONE), ('wood', TIMBER), ('timber', TIMBER), ('steel', STEEL), ('metal', STEEL), ('iron', STEEL), ('concrete', CAST)]
# Name in the map, about where, then its parts: from and to in metres from its middle along it (northwards or, if it runs west to east, eastwards),
# scheme, material, its pylons and how high they are (0: not known), None for those of the map.
KNOWN = [('Крымский мост', 55.734, 37.599, [(-131, 131, SUSPENSION, STEEL, [(-84, 29), (84, 29)])]),        # 47.5 + 168 + 47.5 m
         ('Большой Краснохолмский мост', 55.7367, 37.647, [(-84, 84, TIED, STEEL, [])]),                  # one arch of 168 m
         ('Большеохтинский мост', 59.9427, 30.3995, [(-68, 68, TIED, STEEL, [])]),                        # one of its two arches of 136 m; the map has no outline of the other
         ('Erasmusbrug', 51.9092, 4.4866, [(-156, 226, STAYED, STEEL, [(-58, 139)])]),                    # one pylon; the map calls it a suspension bridge
         ('Brooklyn Bridge', 40.7057, -73.9964, [(-526, 526, SUSPENSION, STONE, None)]),
         ('Tower Bridge', 51.5055, -.0753, [(-122, -43, HAUNCHED, STEEL, []), (-41, 41, BASCULE, STEEL, []), (43, 122, HAUNCHED, STEEL, [])])]      # 82 + 61 + 82 m; its towers are houses of the map

# Two pylons and no word of the structure: these hang from cables, the others of that kind are taken for cable-stayed.
HANGING = {'Verrazzano–Narrows Bridge', 'Williamsburg Bridge', 'Robert F. Kennedy Bridge', 'Bidwell Bar Bridge', 'Punalur Suspension Bridge', 'Ingeniero Candioti', 'Kvalsundbrua', '坭洲水道特大桥', '大沙水道特大桥', '花江峡谷大桥'}


def rows(r):
    for k in range(4):
        try:
            f = pq.ParquetFile(S.open_input_file(r[0]), pre_buffer=True)
            m = pc.equal(f.read_row_group(r[1], columns=['subtype'])['subtype'], 'bridge')
            if not pc.any(m).as_py():
                return []
            q = f.read_row_group(r[1], columns=['class', 'geometry', 'source_tags', 'names', 'height']).filter(m).to_pylist()
            return [(x['class'], x['geometry'], dict(x['source_tags'] or []), (x['names'] or {}).get('primary'), x['height']) for x in q if x['class'] == 'bridge_support' or x['geometry'][1] in (3, 6)]
        except OSError:
            if k == 3:
                raise
            time.sleep(2)


def plan(g):
    """The straight deck in an outline that may have ramps: middle, way along (unit), length, width; metres, or None."""
    ring = shapely.get_coordinates(g.exterior)
    d = np.diff(ring, axis=0)
    l = np.hypot(*d.T)
    if not len(l) or l.sum() < 1:
        return None
    a = np.arctan2(d[:, 1], d[:, 0]) % math.pi
    best, way = 0, 0        # the bearing most of the outline keeps, within two degrees
    for q in a[np.argsort(-l)[:24]]:
        off = np.abs((a - q + math.pi / 2) % math.pi - math.pi / 2)
        n = l[off < .035].sum()
        if n > best:
            m = off < .035
            best, way = n, q + (((a[m] - q + math.pi / 2) % math.pi - math.pi / 2) * l[m]).sum() / n
    u = np.array([math.cos(way), math.sin(way)])
    v = np.array([-u[1], u[0]])
    s, o = ring @ u, ring @ v
    step = max((s.max() - s.min()) / 160, .5)
    cuts = []
    for x in np.arange(s.min() + step / 2, s.max(), step):
        y = []
        for i in range(1, len(s)):
            if (s[i - 1] > x) != (s[i] > x):
                y.append(o[i - 1] + (o[i] - o[i - 1]) * (x - s[i - 1]) / (s[i] - s[i - 1]))
        y.sort()
        cuts.append((x, [(y[i], y[i + 1]) for i in range(0, len(y) - 1, 2)]))
    top = (0,)
    for i in range(0, len(cuts), 5):        # the longest run of cross-sections of one width around one line
        for lo, hi in cuts[i][1]:
            mid, w = (lo + hi) / 2, hi - lo
            if w < 2:
                continue
            ends = []
            for way2 in (-1, 1):
                k, miss = i, 0
                last = i
                while 0 <= k + way2 < len(cuts) and miss < 3:
                    k += way2
                    if any(abs((p + q) / 2 - mid) < max(1.5, .14 * w) and abs(q - p - w) < max(2, .22 * w) for p, q in cuts[k][1]):
                        last, miss = k, 0
                    else:
                        miss += 1
                ends.append(cuts[last][0] + way2 * step / 2)
            long = ends[1] - ends[0]
            if long > top[0]:
                top = (long, (ends[0] + ends[1]) / 2, mid, w)
    if not top[0]:
        return None
    return u * top[1] + v * top[2], u, top[0], top[3]


def decks(found):
    """The bridges among a part of the outlines: name, middle, way, length, width, scheme or None, material, metres in a degree, outline."""
    out = []
    for c, g, t, n, h in found:
        if c in ('bridge_support', 'boardwalk', 'covered'):
            continue
        word = (t.get('bridge:structure') or t.get('bridge:type') or '').lower()
        told = [s for w in word.replace(',', ';').split(';') for k, s in WORDS if k in w][:1]
        scheme = told[0] if told else CANTILEVER if c == 'cantilever' else ARCH if c == 'aqueduct' else None
        moves = {'bascule': BASCULE, 'drawbridge': BASCULE, 'lift': LIFT, 'swing': SWING}.get(t.get('bridge:movable'))
        if moves is not None and scheme in (None, HAUNCHED):
            scheme = moves
        if word == 'trestle' or c == 'trestle':
            scheme = BEAM
        if scheme is None and c == 'viaduct':
            continue
        least = 60 if scheme is not None else 100
        stuff = (t.get('bridge:material') or t.get('material') or '').lower()
        what = [s for k, s in STUFF if k in stuff][:1]
        what = what[0] if what else STEEL if scheme in (TRUSS, CAGE, TIED, SUSPENSION, CANTILEVER, LIFT, SWING, BASCULE) or t.get('railway') else TIMBER if c == 'trestle' else CAST
        g = shapely.from_wkb(g)
        for g in getattr(g, 'geoms', [g]):
            m = g.centroid
            kx, ky = 111320 * math.cos(math.radians(m.y)), 110950
            if g.is_empty or math.hypot((g.bounds[2] - g.bounds[0]) * kx, (g.bounds[3] - g.bounds[1]) * ky) < least - 5:
                continue
            p = plan(shapely.transform(g, lambda q: (q - [m.x, m.y]) * [kx, ky]))
            if p and p[2] >= least and p[3] <= 90:
                out.append([n, m.x + p[0][0] / kx, m.y + p[0][1] / ky, p[1], p[2], p[3], scheme, what, kx, ky, g])
    return out


def main(out):
    keep = out + '/bridges.pkl'
    if os.path.exists(keep):
        found = pickle.load(open(keep, 'rb'))
    else:
        with ThreadPoolExecutor(24) as e:
            found = [x for l in e.map(rows, pickle.load(open('idx-infrastructure.pkl', 'rb'))) for x in l]
        pickle.dump(found, open(keep, 'wb'))
    props = [(shapely.from_wkb(g).centroid, t.get('bridge:support'), h) for c, g, t, n, h in found if c == 'bridge_support' and t.get('bridge:support') in ('pier', 'pylon', 'pillar', 'yes', 'lift_pier', 'pivot_pier')]
    near = shapely.STRtree([p[0] for p in props])
    list_, keep = [], out + '/decks.pkl'
    if os.path.exists(keep):
        parts = pickle.load(open(keep, 'rb'))
    else:
        with ProcessPoolExecutor() as e:
            parts = list(e.map(decks, [found[i:i + 2000] for i in range(0, len(found), 2000)]))
        pickle.dump(parts, open(keep, 'wb'))
    for p in parts:
        for n, x, y, u, long, wide, scheme, what, kx, ky, g in p:
            along = []
            for k in near.query(g.buffer(3e-5), 'intersects'):
                s = float(((np.array([props[k][0].x, props[k][0].y]) - [x, y]) * [kx, ky]) @ u)
                if abs(s) < long / 2 - 4:
                    along.append((s, props[k][1], props[k][2] or 0))
            list_.append([n, x, y, u, long, wide, scheme, what, along, kx, ky, g])
    # Of two outlines of one bridge the one that is told of stays.
    boxes = [shapely.LineString([(b[1] - b[3][0] * b[4] * .4 / b[9], b[2] - b[3][1] * b[4] * .4 / b[10]), (b[1] + b[3][0] * b[4] * .4 / b[9], b[2] + b[3][1] * b[4] * .4 / b[10])]) for b in list_]
    tree, dead = shapely.STRtree(boxes), set()
    for i, b in enumerate(list_):
        for j in tree.query(b[11], 'intersects'):
            if j == i or j in dead or i in dead or shapely.length(shapely.intersection(boxes[j], b[11])) < .6 * shapely.length(boxes[j]) or abs(list_[j][3] @ b[3]) < .97:
                continue
            dead.add(j if (b[6] is not None, len(b[8]), b[4]) >= (list_[j][6] is not None, len(list_[j][8]), list_[j][4]) else i)
    blocks, count, told = [b''] * 4096, 0, 0
    for i, (n, x, y, u, long, wide, scheme, what, along, kx, ky, g) in enumerate(list_):
        if i in dead or abs(y) > 84:
            continue
        if scheme in (BASCULE, LIFT, SWING) and long > 170:        # which part opens the map does not say
            scheme = HAUNCHED
        pieces = [(-long / 2, long / 2, scheme, what, None)]
        for name, la, lo, own in KNOWN:
            if n == name and abs(la - y) < .01 and abs(lo - x) < .02:
                pieces = own
        for a, b, sch, mat, towers in pieces:
            marks = [(s, k, h) for s, k, h in along if a + 4 < s < b - 4]
            pylons = sorted({round(s / 3) * 3: (s, h) for s, k, h in marks if k == 'pylon'}.values()) if towers is None else towers
            if sch is None and pylons:
                sch, mat = SUSPENSION if n in HANGING else STAYED, STEEL if n in HANGING else mat
            high = max([h for s, h in pylons if h] or [0])
            tall = sch in (STAYED, SUSPENSION)
            if tall and not pylons and towers is None:      # `yes` and `pier` of a height far above the others are pylons too
                up = [(s, h) for s, k, h in marks if h and h > 35]
                pylons, high = sorted(up), max([h for s, h in up] or [0])
            at = [s for s, h in pylons] if tall else sorted(s for s, k, h in marks)
            # Two legs of one pier are one place.
            lone = []
            for s in at:
                if lone and s - lone[-1][-1] < max(6, (b - a) * .02):
                    lone[-1].append(s)
                else:
                    lone.append([s])
            at = [sum(q) / len(q) for q in lone]
            if len(at) > 60:
                at = []
            mid = (a + b) / 2
            px, py = x + u[0] * mid / kx, y + u[1] * mid / ky
            turn = round(math.atan2(u[0], u[1]) / (2 * math.pi) * 65536) & 65535
            f = (b - a)
            rec = struct.pack('<iiHHHBBBBB', round(px * 1e7), round(py * 1e7), turn, min(65535, round(f * 10)), min(65535, round(wide * 10)), HAUNCHED if sch is None else sch, mat,
                              (sch is not None) | (2 if tall and at else 0), min(255, round(high / 2)), len(at)) + b''.join(struct.pack('<H', round((s - a) / f * 65535)) for s in at)
            c = int((px + 180) / 360 * 64) % 64
            r = min(63, max(0, int((1 - math.asinh(math.tan(math.radians(py))) / math.pi) / 2 * 64)))
            blocks[r * 64 + c] += rec
            count, told = count + 1, told + (sch is not None)
    packed = [zlib.compress(b, 9) if b else b'' for b in blocks]
    at = np.concatenate([[0], np.cumsum([len(b) for b in packed])]).astype('<u4')
    open(out + '/bridges.bin', 'wb').write(b'BRG1' + at.tobytes() + b''.join(packed))
    print(len(found), 'found,', count, 'kept,', told, 'told of,', 16392 + int(at[-1]), 'bytes, largest block', max(map(len, packed)))


if __name__ == '__main__':
    main(sys.argv[1])
