"""Grows a famous building at five details and writes them for the viewer: pack.py OUT_FOLDER name [name ...]

OUT/<name>-<detail>.bin, deflated: 'GLMK', points, corners, the middle and half the size of the box (seven float32: x y z, x y z, high above the ground), then the
points in five streams (place 3 x uint16 in shares of the box, stuff, gloss; normal as 127 n + 128 and a zero; colour as the square root of linear, a zero; place on the
stuff 2 x uint16 in 1/512 m) and the corners as uint32. Detail 4 is what is left of detail 3 after Blender's Decimate, about two thousand triangles.
"""
import importlib
import struct
import sys
import time
import zlib

import bpy
import numpy as np

from kit import STUFFS, Build
from stuffs import SIZE

PERIOD = np.array([SIZE[n] for n in STUFFS])


def thin(p, n, uv, c, m, f, target):
    """The far shape: points welded, faces collapsed, a colour a face."""
    bpy.ops.wm.read_factory_settings(use_empty=True); me = bpy.data.meshes.new('far'); me.from_pydata(p.tolist(), [], f.tolist()); a = me.color_attributes.new('c', 'FLOAT_COLOR', 'CORNER'); a.data.foreach_set('color', np.column_stack([c[f.ravel(), :3], np.ones(f.size)]).ravel().astype('f'))
    for k in range(len(STUFFS)):
        me.materials.append(bpy.data.materials.new(STUFFS[k]))
    me.polygons.foreach_set('material_index', m[f[:, 0]]); o = bpy.data.objects.new('far', me); bpy.context.collection.objects.link(o); bpy.context.view_layer.objects.active = o
    w = o.modifiers.new('w', 'WELD'); w.merge_threshold = .12; d = o.modifiers.new('d', 'DECIMATE'); d.ratio = min(1, target / len(f)); e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); e.calc_loop_triangles(); k = len(e.loop_triangles); tri = np.empty(k * 3, int); e.loop_triangles.foreach_get('loops', tri); vi = np.empty(len(e.loops), int); e.loops.foreach_get('vertex_index', vi); co = np.empty(len(e.vertices) * 3); e.vertices.foreach_get('co', co); co = co.reshape(-1, 3)
    col = np.empty(len(e.loops) * 4); e.color_attributes['c'].data.foreach_get('color', col); col = col.reshape(-1, 4); poly = np.empty(k, int); e.loop_triangles.foreach_get('material_index', poly); P = co[vi[tri]]; t = P.reshape(-1, 3, 3); N = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); l = np.linalg.norm(N, axis=1); ok = np.repeat(l > 1e-6, 3); N = np.repeat(N / np.maximum(l, 1e-9)[:, None], 3, 0)[ok]; P = P[ok]
    return P, N, np.zeros((len(P), 2)), col[tri][ok], np.repeat(poly, 3)[ok], np.arange(len(P)).reshape(-1, 3)


def parts(k, f):
    """For each point the first point of the piece it hangs together with."""
    par = np.arange(k)
    while True:
        q = par.copy(); lo = par[f].min(1)
        for i in range(3):
            np.minimum.at(q, f[:, i], lo)
        q = q[q]
        if (q == par).all():
            return par
        par = q


def write(path, p, n, uv, c, m, f):
    # what one face lies on begins near zero, so that sixteen bits reach
    par = parts(len(p), f); hi, lo = np.full((len(p), 2), -np.inf), np.full((len(p), 2), np.inf); np.maximum.at(hi, par, uv); np.minimum.at(lo, par, uv); long = (hi - lo)[par].max(1) > 110
    if long.any():      # a wall of a hundred metres and more is cut into pieces, each with its own points
        big = long[f[:, 0]]; t = f[big]; V = np.concatenate([p, n, uv, c], 1)[t]; M = m[t[:, 0]]
        while (cut := np.ptp(V[:, :, 6:8], axis=1).max(1) > 100).any():
            W, w = V[cut], M[cut]; e = np.stack([np.abs(W[:, (k + 1) % 3, 6:8] - W[:, k, 6:8]).max(1) for k in range(3)], 1).argmax(1); r = np.arange(len(W)); A, B, C = W[r, e], W[r, (e + 1) % 3], W[r, (e + 2) % 3]; H = (A + B) / 2; V = np.concatenate([V[~cut], np.stack([A, H, C], 1), np.stack([H, B, C], 1)]); M = np.concatenate([M[~cut], w, w])
        V = V.reshape(-1, V.shape[2]); f = np.concatenate([f[~big], len(p) + np.arange(len(V)).reshape(-1, 3)]); p, n, uv, c = (np.concatenate([x, y]) for x, y in ((p, V[:, :3]), (n, V[:, 3:6]), (uv, V[:, 6:8]), (c, V[:, 8:]))); m = np.concatenate([m, np.repeat(M, 3)]); used = np.unique(f); at = np.zeros(len(p), int); at[used] = np.arange(len(used)); f = at[f]; p, n, uv, c, m = (x[used] for x in (p, n, uv, c, m)); par = parts(len(p), f)
    period = PERIOD[m]; first = np.full((len(p), 2), np.inf)
    np.minimum.at(first, par, uv); uv = uv - np.floor(first[par] / period[:, None]) * period[:, None]; assert uv.max() < 127, (path, uv.max())
    lo, hi = p.min(0), p.max(0); mid, half = (lo + hi) / 2, np.maximum((hi - lo) / 2, 1e-3); q = np.clip(np.rint(((p - mid) / half + 1) * 32767.5), 0, 65535).astype('<u2')
    a = np.zeros((len(p), 20), np.uint8); a[:, 0:6] = q.view(np.uint8).reshape(-1, 6); a[:, 6] = m; a[:, 7] = np.clip(c[:, 3] * 255, 0, 255); a[:, 8:11] = np.clip(np.rint(n * 127 + 128), 0, 255); a[:, 12:15] = np.rint(np.sqrt(np.clip(c[:, :3], 0, 1)) * 255); a[:, 16:20] = np.rint(uv * 512).astype('<u2').view(np.uint8).reshape(-1, 4)
    a, back = np.unique(a, axis=0, return_inverse=True); f = back.reshape(-1)[f]; f = f[(f[:, 0] != f[:, 1]) & (f[:, 1] != f[:, 2]) & (f[:, 0] != f[:, 2])]
    order = np.full(len(a), -1); seen, at = np.unique(f.ravel(), return_index=True); order[seen[np.argsort(at)]] = np.arange(len(seen)); b = np.empty((len(seen), 20), np.uint8); b[order[seen]] = a[seen]; f = order[f]      # points in the order they are met
    raw = b'GLMK' + struct.pack('<II7f', len(b), f.size, *mid, *half, float(hi[2])) + b''.join(b[:, i:j].tobytes() for i, j in ((0, 8), (8, 12), (12, 16), (16, 20))) + f.astype('<u4').tobytes(); z = zlib.compress(raw, 9); open(path, 'wb').write(z); return len(b), len(f), len(z)


def far(name):
    """A lattice has no surface to collapse: its far shape is built, bars and nothing else."""
    b = Build(4); sys.modules[name].build(b); return b.arrays()


if __name__ == '__main__':
    for name in sys.argv[2:]:
        for d in range(4):
            t = time.time(); b = Build(d); importlib.import_module(name).build(b); a = b.arrays(); a = (*a[:5], a[5]); print(name, d, write(f'{sys.argv[1]}/{name}-{d}.bin', *a), '%.1f s' % (time.time() - t), flush=True)
        print(name, 4, write(f'{sys.argv[1]}/{name}-4.bin', *(far(name) if hasattr(sys.modules[name], 'FAR') else thin(*a, 2400))), sorted({STUFFS[k] for k in a[4]}), flush=True)
