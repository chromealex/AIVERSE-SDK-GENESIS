"""Runways of the Earth out of Overture's infrastructure: OUT/runways.bin, for whoever flies. runways.py OUT, after index.py base/infrastructure.

"RWY1", u32 count, then each: longitude and latitude of one end and of the other (i32, degrees x 1e7), u8 width in metres
(0: not known), u8 surface (1 hard, 0 ground or grass, 2 not known), u8 length of the name, the name in UTF-8. Little-endian."""
import math, pickle, struct, sys
from concurrent.futures import ThreadPoolExecutor
import pyarrow.compute as pc, pyarrow.fs as fs, pyarrow.parquet as pq, shapely

S = fs.S3FileSystem(anonymous=True, region='us-west-2')
HARD = {'asphalt', 'concrete', 'paved', 'concrete:plates', 'bitumen', 'chipseal', 'tarmac'}


def rows(r):
    f = pq.ParquetFile(S.open_input_file(r[0]), pre_buffer=True)
    m = pc.equal(f.read_row_group(r[1], columns=['class'])['class'], 'runway')
    return f.read_row_group(r[1], columns=['geometry', 'names', 'source_tags']).filter(m).to_pylist() if pc.any(m).as_py() else []


def metres(a, b):
    return math.hypot((b[0] - a[0]) * math.cos(math.radians(a[1])), b[1] - a[1]) * 111195


def axis(g):
    """Both ends and the width: of a line, or of a strip drawn as four corners."""
    p = list(shapely.get_coordinates(g))
    if g.geom_type == 'LineString':
        return p[0], p[-1], 0
    if g.geom_type != 'Polygon' or len(p) != 5:
        return None
    a, b = sorted(range(4), key=lambda i: metres(p[i], p[i + 1]))[:2]
    return (p[a] + p[a + 1]) / 2, (p[b] + p[b + 1]) / 2, metres(p[a], p[a + 1])


with ThreadPoolExecutor(48) as e:
    found = [x for l in e.map(rows, pickle.load(open('idx-infrastructure.pkl', 'rb'))) for x in l]
out = []
for q in found:
    g = axis(shapely.from_wkb(q['geometry']))
    if not g or metres(g[0], g[1]) < 250:
        continue
    tags, wide = dict(q['source_tags'] or []), g[2]
    try:
        wide = float(tags['width'].split()[0].replace(',', '.')) or wide
    except (KeyError, ValueError, IndexError):
        pass
    name = (tags.get('ref') or (q['names'] or {}).get('primary') or '').encode()[:40]
    ends = [round(v * 1e7) for v in (*g[0], *g[1])]
    out.append(struct.pack('<4i3B', *ends, min(255, round(wide)), 1 if tags.get('surface') in HARD else 0 if 'surface' in tags else 2, len(name)) + name)
open(sys.argv[1] + '/runways.bin', 'wb').write(b'RWY1' + struct.pack('<I', len(out)) + b''.join(out))
print(len(found), 'found,', len(out), 'kept')
