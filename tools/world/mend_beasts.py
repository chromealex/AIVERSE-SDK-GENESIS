#!/usr/bin/env python3
"""Mends finished bodies of animals (.glb.gz) so that no walk opens them (examples/world/skin_check.cpp finds what to mend).

    mend_beasts.py [--backs] [--soften] BODY.glb.gz ...

Always: points of the skin at one place get the same weights; what is wound against its normals and what is closed but inside out is turned round.
--backs:  leaves, collars and wing feathers that are one sheet thick get their other side: the scene does not draw the back of a skin.
--soften: where one leg ends beside the other (the groin), weights change over a hand's breadth instead of over one edge.
Needs numpy. Running it twice changes nothing more, except --soften.
"""
import gzip, json, struct, sys
import numpy as np

KINDS = {5120: np.int8, 5121: np.uint8, 5122: np.int16, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}
WIDE = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}


class Body:
    def __init__(self, path):
        self.path = path
        b = gzip.open(path).read()
        n = struct.unpack('<I', b[12:16])[0]
        self.j = json.loads(b[20:20 + n])
        self.bin = b[28 + n:]
        self.new = {}

    def get(self, i):
        if i in self.new:
            return self.new[i]
        a = self.j['accessors'][i]
        v = self.j['bufferViews'][a['bufferView']]
        assert 'byteStride' not in v or v['byteStride'] == np.dtype(KINDS[a['componentType']]).itemsize * WIDE[a['type']]
        return np.frombuffer(self.bin, KINDS[a['componentType']], a['count'] * WIDE[a['type']], v.get('byteOffset', 0) + a.get('byteOffset', 0)).reshape(a['count'], -1).copy()

    def put(self, i, x):
        self.new[i] = x

    def save(self):
        """Every accessor gets a piece of the buffer of its own again; pictures and the like stay as they are."""
        out, views = bytearray(), []
        def add(raw, view):
            while len(out) % 4:
                out.append(0)
            views.append({**{k: v for k, v in view.items() if k not in ('byteOffset', 'byteLength', 'byteStride')}, 'byteOffset': len(out), 'byteLength': len(raw)})
            out.extend(raw)
            return len(views) - 1
        old, taken = self.j['bufferViews'], {}
        for i, a in enumerate(self.j['accessors']):
            x = self.get(i)
            if i in self.new:
                a['count'] = len(x)
                kind = KINDS[a['componentType']]
                if a['type'] == 'SCALAR' and x.max() > np.iinfo(kind).max:
                    a['componentType'], kind = 5125, np.uint32
                x = x.astype(kind)
                if 'min' in a:
                    a['min'], a['max'] = x.min(0).tolist(), x.max(0).tolist()
            a.pop('byteOffset', None)
            a['bufferView'] = add(x.tobytes(), old[a['bufferView']])
        for im in self.j.get('images', []):
            if 'bufferView' in im:
                v = old[im['bufferView']]
                im['bufferView'] = add(self.bin[v.get('byteOffset', 0):v.get('byteOffset', 0) + v['byteLength']], v)
        while len(out) % 4:
            out.append(0)
        self.j['bufferViews'], self.j['buffers'] = views, [{'byteLength': len(out)}]
        t = json.dumps(self.j, separators=(',', ':'), ensure_ascii=False).encode()
        t += b' ' * (-len(t) % 4)
        b = b'glTF' + struct.pack('<II', 2, 28 + len(t) + len(out)) + struct.pack('<I', len(t)) + b'JSON' + t + struct.pack('<I', len(out)) + b'BIN\0' + bytes(out)
        with open(self.path, 'wb') as f:
            f.write(gzip.compress(b, 9, mtime=0))


def full(joints, weights, bones):
    w = np.zeros((len(joints), bones))
    np.add.at(w, (np.arange(len(joints))[:, None], joints.astype(int)), weights)
    return w


def four(w):
    j = np.argsort(-w, 1)[:, :4]
    x = np.take_along_axis(w, j, 1)
    x /= x.sum(1, keepdims=True)
    return np.where(x > 0, j, 0), x


def mend(b, prim, bones, backs, soften):
    at = prim['attributes']
    p, n = b.get(at['POSITION']).astype(float), b.get(at['NORMAL']).astype(float)
    f = b.get(prim['indices']).reshape(-1, 3).astype(int)
    size = np.linalg.norm(p.max(0) - p.min(0))
    _, one = np.unique(np.round(p / (size * 2e-5)).astype(np.int64), axis=0, return_inverse=True)
    one = one.reshape(-1)
    m = one.max() + 1
    said, what = [], []
    # Weights: one place, one set of them.
    jw = b.get(at['WEIGHTS_0'])
    scale = np.iinfo(jw.dtype).max if jw.dtype.kind == 'u' else 1
    w = full(b.get(at['JOINTS_0']), jw / scale, bones)
    mean = np.zeros((m, bones))
    np.add.at(mean, one, w)
    mean /= mean.sum(1, keepdims=True)
    if soften:
        e = np.concatenate([one[f[:, [0, 1]]], one[f[:, [1, 2]]], one[f[:, [2, 0]]]])
        e = np.unique(np.sort(e[e[:, 0] != e[:, 1]], 1), axis=0)
        q = np.zeros((m, 3)); q[one] = p
        # How hard two neighbours part, per length of the body; what is near such an edge is evened out, the rest stays.
        hard = np.abs(mean[e[:, 0]] - mean[e[:, 1]]).sum(1) / np.maximum(np.linalg.norm(q[e[:, 0]] - q[e[:, 1]], axis=1), size * .002) * size
        share = np.zeros(m)
        for k in (0, 1):
            np.maximum.at(share, e[:, k], np.clip((hard - 25) / 25, 0, 1))
        for _ in range(8):
            wide = share.copy()
            for a, c in (e.T, e.T[::-1]):
                np.maximum.at(wide, a, share[c] * .88)
            share = wide
        deg = np.bincount(e.ravel(), minlength=m)[:, None]
        for _ in range(12):
            s = np.zeros_like(mean)
            np.add.at(s, e[:, 0], mean[e[:, 1]]); np.add.at(s, e[:, 1], mean[e[:, 0]])
            mean = mean + (s / np.maximum(deg, 1) - mean) * (share * .6)[:, None] * (deg > 0)
        said.append(f'{(share > .1).sum()} places softened')
    j4, w4 = four(mean[one])
    if np.abs(full(j4, w4, bones) - w).max() > .01:
        said.append(f'{(np.abs(full(j4, w4, bones) - w).max(1) > .01).sum()} weights changed')
        b.put(at['JOINTS_0'], j4)
        b.put(at['WEIGHTS_0'], np.round(w4 * scale) if scale > 1 else w4)
    # Parts of the skin.
    up = np.arange(m)
    def root(i):
        while up[i] != i:
            up[i] = up[up[i]]; i = up[i]
        return i
    for t in one[f]:
        for k in (1, 2):
            up[root(t[k])] = root(t[0])
    part = np.array([root(i) for i in one[f[:, 0]]])
    g = np.cross(p[f[:, 1]] - p[f[:, 0]], p[f[:, 2]] - p[f[:, 0]])
    along = np.einsum('ij,ij->i', g, n[f].sum(1))
    more = []
    for k in np.unique(part):
        i = np.flatnonzero(part == k)
        if along[i].sum() < 0 and len(i) > 2:
            f[i] = f[i][:, ::-1]; said.append(f'{len(i)} triangles turned')
        if len(i) > 100 or backs:
            e = np.sort(np.concatenate([one[f[i][:, [0, 1]]], one[f[i][:, [1, 2]]], one[f[i][:, [2, 0]]]]), 1)
            _, c = np.unique(e[e[:, 0] != e[:, 1]], axis=0, return_counts=True)
            if (c == 1).any():
                if backs:
                    more.append(f[i])
            elif np.einsum('ij,ij->i', p[f[i][:, 0]] - p[f[i]].mean((0, 1)), np.cross(p[f[i][:, 1]] - p[f[i][:, 0]], p[f[i][:, 2]] - p[f[i][:, 0]])).sum() < 0:
                q = np.unique(f[i])
                x = b.get(at['NORMAL'])
                x[q] = -x[q]
                b.put(at['NORMAL'], x)
                f[i] = f[i][:, ::-1]; said.append(f'{len(i)} triangles of a closed skin were inside out')
    if more:
        more = np.concatenate(more)
        used, back = np.unique(more, return_inverse=True)
        back = back.reshape(-1, 3) + len(p)
        for name, a in at.items():
            x = b.get(a)
            y = x[used]
            b.put(a, np.concatenate([x, -y if name == 'NORMAL' else y]))
        f = np.concatenate([f, back[:, ::-1]])
        said.append(f'{len(more)} backs')
    if said:
        b.put(prim['indices'], f.reshape(-1, 1))
    return said


def main():
    names = [a for a in sys.argv[1:] if not a.startswith('--')]
    if not names:
        sys.exit(__doc__)
    for path in names:
        b, any_ = Body(path), False
        bones = max(len(s['joints']) for s in b.j['skins'])
        for mesh in b.j['meshes']:
            for prim in mesh['primitives']:
                if b.j['materials'][prim['material']].get('doubleSided') or 'JOINTS_0' not in prim['attributes']:
                    continue
                said = mend(b, prim, bones, '--backs' in sys.argv, '--soften' in sys.argv)
                if said:
                    any_ = True
                    print(path.rsplit('/', 1)[-1], mesh.get('name'), b.j['materials'][prim['material']]['name'], '; '.join(said))
        if any_:
            b.save()


main()
