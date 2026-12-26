"""Models are drawn with their backs culled. This finds the parts of a model that are wound inside out and turns them round, and gives a
second triangle, wound the other way, to the few whose back is really seen: the lining of a robe, the fin of a fish, a sheet of glass.

    python3 tools/world/sides.py [--check] FILE ...      # things.bin, people.bin, models.bin, examples/atlas/sea/*.bin

It writes the files in place; --check only tells, and ends with 1 if a file has something to mend. sides.cpp casts the rays: a back is seen when a ray from it leaves the model, not counting what goes into the ground under it.
What shines through (Undersea.h draws it from both sides) is left alone. Needs numpy, scipy and a C++ compiler.
"""
import os, struct, subprocess, sys, tempfile, zlib
from pathlib import Path

import numpy as np
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components

RAYS = 128
CLEAR = {'moonjelly', 'crownjelly', 'atolla', 'plan_radial'}      # SeaLife::clear
GLAZED = {*range(8), 21}      # town::kGlazed: close by one looks through the windows into them, so Street.h draws their finest mesh from both sides


def caster(folder):
    out = Path(folder) / 'sides'
    subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++20', '-O3', '-o', str(out), str(Path(__file__).with_name('sides.cpp')), '-pthread'], check=True)
    return out


def pieces(k):
    """The number of the piece every triangle belongs to: neighbours walk their common edge in opposite directions. k: welded corners."""
    m = int(k.max()) + 1; e = np.concatenate([k[:, [0, 1]], k[:, [1, 2]], k[:, [2, 0]]]).astype(np.int64); i = np.tile(np.arange(len(k)), 3)
    key, back = e[:, 0] * m + e[:, 1], e[:, 1] * m + e[:, 0]; o = np.argsort(key, kind='stable'); at = np.minimum(np.searchsorted(key[o], back), len(o) - 1); hit = key[o][at] == back
    return connected_components(coo_matrix((np.ones(hit.sum()), (i[hit], i[o][at[hit]])), shape=(len(k), len(k))), directed=False)[1]


def mend(cast, folder, p, tri, ground):
    """Which triangles to turn round and which to double, or None: nothing. A triangle that has its twin already counts as mended."""
    q = np.asarray(tri, np.int64).reshape(-1, 3); p = np.asarray(p, '<f4')
    if not len(q): return None
    _, w = np.unique(np.round(p / max(np.ptp(p), 1e-9) * 30000), axis=0, return_inverse=True); k = w.ravel()[q]
    turn = np.take_along_axis(k, (k.argmin(1)[:, None] + np.arange(3)) % 3, 1); m = int(k.max()) + 1
    code = lambda a: (a[:, 0].astype(object) * m + a[:, 1]) * m + a[:, 2] if m > 2_000_000 else (a[:, 0].astype(np.int64) * m + a[:, 1]) * m + a[:, 2]
    twin = np.isin(code(turn[:, [0, 2, 1]]), code(turn)); one = ~twin; flat = (k[:, 0] == k[:, 1]) | (k[:, 1] == k[:, 2]) | (k[:, 0] == k[:, 2]); one &= ~flat
    if not one.any(): return None
    file = Path(folder) / 'm.raw'; file.write_bytes(np.array([len(p), len(q), ground], '<u4').tobytes() + p.tobytes() + q.astype('<u4').tobytes())
    subprocess.run([str(cast), str(RAYS)], input=f'{file}\n', text=True, check=True); seen = np.fromfile(file.with_suffix('.seen'), np.uint8).reshape(-1, 2).astype(float)
    v = p[q]; area = np.linalg.norm(np.cross(v[:, 1] - v[:, 0], v[:, 2] - v[:, 0]), axis=1); c = np.zeros(len(q), int); c[one] = pieces(k[one]) + 1
    bad = np.bincount(c, area * seen[:, 1]) > 4 * np.bincount(c, area * seen[:, 0]) + 1e-12; flip = bad[c] & one; more = (np.where(flip, seen[:, 0], seen[:, 1]) > 0) & one
    # The odd ray finds a way after all, another one every time: what has been mended is left alone.
    return (flip, more) if flip.any() or more.sum() > max(len(q) * (.03 if twin.any() else .01), 2) else None


def apply(tri, flip, more, corners, limit):
    """New triangles, and for the corners that turned triangles share with others the numbers of those to copy: (tri, copied, turned)."""
    q = np.asarray(tri, np.int64).reshape(-1, 3).copy(); a = np.zeros(corners, bool); b = a.copy(); a[q[flip]] = True; b[q[~flip]] = True; both = np.flatnonzero(a & b)
    if corners + len(both) > limit: raise SystemExit('too many corners')
    to = np.arange(corners); to[both] = corners + np.arange(len(both)); q[flip] = to[q[flip]][:, [0, 2, 1]]; turned = np.concatenate([a & ~b, np.ones(len(both), bool)])
    return np.concatenate([q, q[more][:, [0, 2, 1]]]), both, turned


def octa(e):
    """The opposite way of a normal kept as an octahedron, two shorts."""
    f = e.astype(float) / 32767; z = 1 - abs(f).sum(1); s = np.where(f >= 0, 1., -1.); low = z < 0; xy = np.where(low[:, None], (1 - abs(f[:, ::-1])) * s, f); n = -np.column_stack([xy, z])
    n /= abs(n).sum(1)[:, None]; s = np.where(n[:, :2] >= 0, 1., -1.); return np.round(np.where((n[:, 2] < 0)[:, None], (1 - abs(n[:, 1::-1])) * s, n[:, :2]) * 32767).astype('<i2')


def rows(b, at, n, wide): return np.frombuffer(b, np.uint8, n * wide, at).reshape(n, wide).copy()
def padded(b): return b + b'\0' * (-len(b) % 4)


class Mender:
    def __init__(self, folder): self.folder, self.cast, self.told = folder, caster(folder), []

    def mesh(self, name, v, tri, p, ground, turn, limit=65535, both_ways=False):
        """v: rows of bytes. turn(rows): the same with opposite normals. both_ways: it is drawn from both sides, so no triangle needs a second. Returns v and tri."""
        r = mend(self.cast, self.folder, p, tri, ground)
        if not r: return v, np.asarray(tri, np.int64)
        flip, more = r; more &= not both_ways
        if both_ways and not flip.any(): return v, np.asarray(tri, np.int64)
        q, both, turned = apply(tri, flip, more, len(v), limit); v = np.concatenate([v, v[both]]); v[turned] = turn(v[turned])
        self.told.append(f'{name}: {len(flip)} triangles, turned {int(flip.sum())}, from both sides {int(more.sum())}'); return v, q.ravel()

    # ---- town/street: twenty bytes a corner, millimetres
    def street(self, b, head):
        sizes, d = head; out, data = bytearray(b[:d]), []
        def turn(x): x[:, 8:12] = octa(x[:, 8:12].copy().view('<i2')).view(np.uint8).reshape(-1, 4); return x
        for name, at, *clear in sizes:
            nv, ni = struct.unpack_from('<2I', b, at); v = rows(b, d, nv, 20); ix = np.frombuffer(b, '<u2', ni, d + nv * 20); d += nv * 20 + ((ni * 2 + 3) & ~3)
            v, ix = self.mesh(name, v, ix, v[:, :6].copy().view('<i2') * .001, 1, turn, both_ways=any(clear)); struct.pack_into('<2I', out, at, len(v), len(ix)); data.append(v.tobytes() + padded(ix.astype('<u2').tobytes()))
        return bytes(out) + b''.join(data) + b[d:]

    def people(self, b):
        n = struct.unpack_from('<3I', b, 4); one = 56 + n[1] * 12; return self.street(b, ([(f'people {k} {l}', 16 + k * one + 24 + 8 * l) for k in range(n[0]) for l in range(4)], 16 + n[0] * one + ((n[0] * n[2] * (3 + 3 * n[1]) * 2 + 3) & ~3)))

    def things(self, b): n = struct.unpack_from('<I', b, 4)[0]; return self.street(b, ([(f'thing {k} {l}', 8 + k * 44 + 12 + 8 * l, k in GLAZED and l == 0) for k in range(n) for l in range(4)], 8 + n * 44))

    # ---- traffic: sixteen bytes a corner
    def traffic(self, b):
        out, at = [b[:12]], 12
        def turn(x): x[:, 8:11] = (-np.maximum(x[:, 8:11].view(np.int8), -127)).view(np.uint8); return x
        for _ in range(struct.unpack_from('<I', b, 8)[0]):
            name = b[at:at + 16].split(b'\0')[0].decode(); size = max(struct.unpack_from('<3f', b, at + 16)) / 32767; out.append(b[at:at + 88]); at += 88
            for l in range(4):
                nv, nf = struct.unpack_from('<2I', b, at); at += 8; kind = '<u4' if nv > 65535 else '<u2'; v = rows(b, at, nv, 16); ix = np.frombuffer(b, kind, nf * 3, at + nv * 16); at = (at + nv * 16 + nf * 3 * int(kind[2]) + 3) & ~3
                v, ix = self.mesh(f'{name} {l}', v, ix, v[:, :6].copy().view('<i2') * size, 0, turn, 65535 if nv <= 65535 else 400000); out.append(struct.pack('<2I', len(v), len(ix) // 3) + padded(v.tobytes() + ix.astype(kind).tobytes()))
        return b''.join(out) + b[at:]

    # ---- the sea: sixteen bytes a corner
    def sea(self, b, name):
        if name in CLEAR: return b
        n = struct.unpack_from('<I', b)[0]; at = 4 + 12 * n; head, data = bytearray(b[:at]), []
        def turn(x): x[:, 8:11] = (-np.maximum(x[:, 8:11].view(np.int8), -127)).view(np.uint8); return x
        for l in range(n):
            nv, ni, half = struct.unpack_from('<2If', b, 4 + 12 * l); v = rows(b, at, nv, 16); ix = np.frombuffer(b, '<u2', ni, at + nv * 16); at += nv * 16 + ((ni * 2 + 3) & ~3)
            v, ix = self.mesh(f'{name} {l}', v, ix, v[:, :6].copy().view('<i2') / 32767 * half, 0, turn); struct.pack_into('<2I', head, 4 + 12 * l, len(v), len(ix)); data.append(v.tobytes() + padded(ix.astype('<u2').tobytes()))
        return bytes(head) + b''.join(data) + b[at:]

    def file(self, path):
        raw = path.read_bytes(); packed = raw[:1] == b'\x78'; b = zlib.decompress(raw) if packed else raw; self.told = []
        new = self.people(b) if b[:4] == b'GPP2' else self.things(b) if b[:4] == b'GST2' else self.traffic(b) if b[:4] == b'GTRM' else self.sea(b, path.stem)
        if new == b: return None
        return zlib.compress(new, 9) if packed else new


def main(args):
    check = '--check' in args; files = [Path(a) for a in args if a != '--check']; found = False
    if not files: raise SystemExit(__doc__)
    with tempfile.TemporaryDirectory() as folder:
        m = Mender(folder)
        for f in files:
            new = m.file(f)
            if new is None: print(f, 'needs nothing'); continue
            found = True; print(f, f'{f.stat().st_size} -> {len(new)} bytes'); print('\n'.join('  ' + t for t in m.told))
            if not check: f.write_bytes(new)
    return int(check and found)


if __name__ == '__main__': sys.exit(main(sys.argv[1:]))
