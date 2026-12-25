"""What the makers of street things share: meshes of plain materials from Blender, the file examples/world/Street.h reads, pictures.

A corner is 20 bytes: x y z in mm (int16), what it is made of, the layer of its picture (255: none); the normal as an octahedron
(2 x int16); colour as square roots and roughness (4 x uint8); u v (2 x uint16, 1/65535).
The file: 'GST2', models, then for a model its length, width, height (float) and four details of (corners, indices), then the corners and indices (uint16) of all.
"""
import math
import struct

import numpy as np

# what a corner is made of; examples/world/Street.h knows the same numbers
PLAIN, SIDE, TOP, END, GLASS, WHEEL, METAL, WHITE, RED, AMBER, PLATE, SIGN, INSIDE, LEAF, CLOTH, GLOW = range(16)
KIND = np.dtype([('at', '<i2', 3), ('made', 'u1'), ('layer', 'u1'), ('n', '<i2', 2), ('color', 'u1', 4), ('uv', '<u2', 2)])


def octahedron(n):
    n = np.asarray(n, float)
    n = n / np.maximum(np.abs(n).sum(-1, keepdims=True), 1e-9)
    o = np.where(n[..., 2:] < 0, (1 - np.abs(n[..., 1::-1])) * np.where(n[..., :2] >= 0, 1, -1), n[..., :2])
    return np.round(np.clip(o, -1, 1) * 32767).astype('<i2')


class Mesh:
    """Triangles with a value of everything at every corner."""
    def __init__(self):
        self.parts = []

    def add(self, p, n, made, color=(.5, .5, .5), rough=.6, uv=None, layer=255):
        """p, n: (triangles, 3, 3); color linear."""
        p = np.asarray(p, float).reshape(-1, 3, 3)
        if not len(p):
            return self
        a = np.zeros((len(p), 3), KIND)
        a['at'] = np.round(np.clip(p, -32.7, 32.7) * 1000)
        a['made'] = np.asarray(made).reshape(-1, 1) if np.ndim(made) else made
        a['layer'] = layer
        a['n'] = octahedron(np.broadcast_to(n, p.shape))
        a['color'][..., :3] = np.round(np.sqrt(np.clip(np.broadcast_to(color, p.shape), 0, 1)) * 255)
        a['color'][..., 3] = np.round(np.broadcast_to(np.asarray(rough, float), p.shape[:2]) * 255)
        if uv is not None:
            a['uv'] = np.round(np.clip(uv, 0, 1) * 65535)
        self.parts.append(a)
        return self

    def __iadd__(self, other):
        self.parts += other.parts
        return self

    def moved(self, by=(0, 0, 0), turn=0., scale=1.):
        c, s = math.cos(turn), math.sin(turn)
        o = Mesh()
        for a in self.parts:
            b = a.copy()
            v = a['at'] * (scale / 1000)
            b['at'][..., 0] = np.round((v[..., 0] * c - v[..., 1] * s + by[0]) * 1000)
            b['at'][..., 1] = np.round((v[..., 0] * s + v[..., 1] * c + by[1]) * 1000)
            b['at'][..., 2] = np.round((v[..., 2] + by[2]) * 1000)
            n = normals_of(a['n'])
            b['n'] = octahedron(np.stack([n[..., 0] * c - n[..., 1] * s, n[..., 0] * s + n[..., 1] * c, n[..., 2]], -1))
            o.parts.append(b)
        return o

    def __len__(self):
        return sum(len(a) for a in self.parts)

    def packed(self):
        a = np.concatenate(self.parts).reshape(-1) if self.parts else np.zeros(0, KIND)
        u, back = np.unique(a, return_inverse=True)
        if len(u) > 65535:
            raise SystemExit(f'{len(u)} corners do not fit')
        # corners in the order triangles meet them, for the caches of the card
        first = np.full(len(u), len(back))
        np.minimum.at(first, back, np.arange(len(back)))
        order = np.argsort(first)
        rank = np.empty(len(u), int)
        rank[order] = np.arange(len(u))
        return u[order].tobytes(), rank[back].astype('<u2').tobytes(), len(u), len(back)


def normals_of(o):
    e = np.asarray(o, float) / 32767
    z = 1 - np.abs(e[..., 0]) - np.abs(e[..., 1])
    x = np.where(z < 0, (1 - np.abs(e[..., 1])) * np.where(e[..., 0] >= 0, 1, -1), e[..., 0])
    y = np.where(z < 0, (1 - np.abs(e[..., 0])) * np.where(e[..., 1] >= 0, 1, -1), e[..., 1])
    n = np.stack([x, y, z], -1)
    return n / np.linalg.norm(n, axis=-1, keepdims=True)


def write(path, models):
    """models: (size, [Mesh of four details])."""
    head = data = b''
    for size, details in models:
        head += struct.pack('<3f', *size)
        for m in details:
            a, b, n, k = m.packed()
            head += struct.pack('<2I', n, k)
            data += a + b + b'\0' * (-len(b) % 4)
    open(path, 'wb').write(b'GST2' + struct.pack('<I', len(models)) + head + data)


# ---- shapes, made with numpy alone: exact normals, as many sides as asked

def facets(v, f):
    p = np.asarray(v, float)[np.asarray(f, int)]
    n = np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0])
    return p, (n / np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12))[:, None].repeat(3, 1)


def smooth(v, f, angle=40):
    """Normals averaged over the faces around a corner that turn less than `angle` from each other."""
    v, f = np.asarray(v, float), np.asarray(f, int)
    p = v[f]
    big = np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0])
    n = big / np.maximum(np.linalg.norm(big, axis=1, keepdims=True), 1e-15)
    _, same = np.unique(np.round(v * 2e4).astype(np.int64), axis=0, return_inverse=True)
    corner = same.reshape(-1)[f].reshape(-1)
    face = np.repeat(np.arange(len(f)), 3)
    order = np.argsort(corner, kind='stable')
    out = np.zeros((len(corner), 3))
    limit = math.cos(math.radians(angle))
    start = np.flatnonzero(np.r_[True, np.diff(corner[order]) > 0])
    for a, b in zip(start, np.r_[start[1:], len(order)]):
        i = order[a:b]
        m = n[face[i]]
        out[i] = ((m @ m.T) > limit).astype(float) @ big[face[i]]
    return p, (out / np.maximum(np.linalg.norm(out, axis=1, keepdims=True), 1e-15)).reshape(-1, 3, 3)


def grid(rows, closed=True):
    """Rings of equal length joined to a skin; the outside is on the right of a ring that goes on."""
    rows = np.asarray(rows, float)
    a, b = rows.shape[:2]
    i, j = np.meshgrid(np.arange(a - 1), np.arange(b if closed else b - 1), indexing='ij')
    k = (j + 1) % b
    q = np.stack([i * b + j, i * b + k, (i + 1) * b + k, (i + 1) * b + j], -1).reshape(-1, 4)
    return rows.reshape(-1, 3), np.vstack([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])


def tube(line, radius, sides=8, caps=True):
    """A pipe along points; radius a number or one for every point."""
    line = np.asarray(line, float)
    r = np.broadcast_to(radius, len(line))
    d = np.gradient(line, axis=0)
    d /= np.linalg.norm(d, axis=1, keepdims=True)
    a = np.cross(d[0], [0, 0, 1.] if abs(d[0][2]) < .9 else [1., 0, 0])
    rows, t = [], np.linspace(0, 2 * np.pi, sides, endpoint=False)
    for p, w, q in zip(line, d, r):
        a = a - w * (a @ w)
        a /= np.linalg.norm(a)
        b = np.cross(w, a)
        rows.append(p + q * (np.cos(t)[:, None] * a + np.sin(t)[:, None] * b))
    v, f = grid(rows)
    if caps:
        n = len(v)
        v = np.vstack([v, line[:1], line[-1:]])
        k = np.arange(sides)
        l = (len(line) - 1) * sides
        f = np.vstack([f, np.stack([np.full(sides, n), (k + 1) % sides, k], 1), np.stack([np.full(sides, n + 1), l + k, l + (k + 1) % sides], 1)])
    return v, f


def lathe(profile, sides=24, axis=2):
    """Points (radius, along the axis) turned around it."""
    q = np.asarray(profile, float)
    t = np.linspace(0, 2 * np.pi, sides, endpoint=False)
    rows = [np.stack([r * np.cos(t), r * np.sin(t), np.full(sides, h)], 1) for r, h in q]
    v, f = grid(rows)
    if axis == 1:
        v = np.stack([v[:, 0], v[:, 2], -v[:, 1]], 1)
    if axis == 0:
        v = np.stack([v[:, 2], v[:, 0], v[:, 1]], 1)
    return v, f


def box(x0, x1, y0, y1, z0, z1, bevel=0.):
    """A block; with a bevel its edges are cut once."""
    c, h = np.array([x0 + x1, y0 + y1, z0 + z1]) / 2, np.array([x1 - x0, y1 - y0, z1 - z0]) / 2
    if not bevel:
        v = np.array([[x, y, z] for x in (-1, 1) for y in (-1, 1) for z in (-1, 1)], float) * h + c
        return v, np.array([[0, 1, 3], [0, 3, 2], [4, 6, 7], [4, 7, 5], [0, 4, 5], [0, 5, 1], [2, 3, 7], [2, 7, 6], [0, 2, 6], [0, 6, 4], [1, 5, 7], [1, 7, 3]])
    from scipy.spatial import ConvexHull
    b = min(bevel, h.min() * .9)
    p = np.vstack([np.array([[x, y, z] for x in (-1, 1) for y in (-1, 1) for z in (-1, 1)], float) * (h - b * (1 - np.eye(3)[k])) for k in range(3)])
    q = ConvexHull(p)
    f = q.simplices.copy()
    out = np.einsum('ij,ij->i', np.cross(p[f[:, 1]] - p[f[:, 0]], p[f[:, 2]] - p[f[:, 0]]), q.equations[:, :3]) < 0
    f[out] = f[out][:, ::-1]
    return p + c, f


def thin(v, f, count):
    """Fewer triangles, by Blender."""
    import bpy
    if len(f) <= count:
        return np.asarray(v, float), np.asarray(f, int)
    me = bpy.data.meshes.new('t')
    me.from_pydata(np.asarray(v).tolist(), [], np.asarray(f).tolist())
    o = bpy.data.objects.new('t', me)
    bpy.context.collection.objects.link(o)
    d = o.modifiers.new('d', 'DECIMATE')
    d.ratio = count / len(f)
    d.use_symmetry = True
    d.symmetry_axis = 'Y'
    bpy.context.view_layer.update()
    e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
    e.calc_loop_triangles()
    a = np.zeros(len(e.vertices) * 3)
    e.vertices.foreach_get('co', a)
    b = np.zeros(len(e.loop_triangles) * 3, np.int32)
    e.loop_triangles.foreach_get('vertices', b)
    bpy.data.objects.remove(o)
    return a.reshape(-1, 3), b.reshape(-1, 3)
