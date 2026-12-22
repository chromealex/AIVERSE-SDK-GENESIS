"""Figures for the statues of a place: a draped woman, a warrior and a horse, each at three details, kept in standing.npz beside this file.

    python3 tools/landmarks/standing.py MAKEHUMAN_DATA examples/world/walk/zebra.glb

The bodies are the open MakeHuman base mesh (CC0 1.0) through tools/street/people.py, the horse is our own zebra without its stripes; robes, shields and the
pose are made here. They stand for the statues of a place by their size, stance and stuff; none is a copy of a sculptor's work.
"""
import json
import math
import struct
import sys
from pathlib import Path

import bpy
import numpy as np

HERE = Path(__file__).parent
sys.path.insert(0, str(HERE.parent / 'street'))


def thin(v, f, count):
    bpy.ops.wm.read_factory_settings(use_empty=True); me = bpy.data.meshes.new('m'); me.from_pydata(v.tolist(), [], f.tolist()); o = bpy.data.objects.new('o', me); bpy.context.collection.objects.link(o); bpy.context.view_layer.objects.active = o
    w = o.modifiers.new('w', 'WELD'); w.merge_threshold = .002; d = o.modifiers.new('d', 'DECIMATE'); d.ratio = min(1, count / len(f)); e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); e.calc_loop_triangles()
    p = np.empty(len(e.vertices) * 3); e.vertices.foreach_get('co', p); t = np.empty(len(e.loop_triangles) * 3, int); e.loop_triangles.foreach_get('vertices', t); return p.reshape(-1, 3), t.reshape(-1, 3)


def robe(v, w, top, foot, wide, folds):
    """Cloth round the body between two heights: as far out as the body goes, folds that open downwards."""
    keep = w[:, 7:13].sum(1) < .25; p = v[keep]; n, m = 72, 44; th = np.linspace(0, 2 * math.pi, n + 1)[:-1]; rows, mid = [], []
    for z in np.linspace(top, foot, m):
        q = p[np.abs(p[:, 2] - z) < .035]; c = (q[:, :2].min(0) + q[:, :2].max(0)) / 2; a = np.arctan2(*(q[:, :2] - c).T[::-1]); r = np.hypot(*(q[:, :2] - c).T); reach = np.array([(r * np.cos(np.angle(np.exp(1j * (a - t))))).max() for t in th]); mid.append(c); rows.append(reach)
    rows = np.array(rows); mid = np.array(mid); k = np.exp(-.5 * (np.arange(-8, 9) / 3.) ** 2); k /= k.sum(); smooth = lambda x: np.apply_along_axis(lambda u: np.convolve(np.pad(u, 8, 'edge'), k, 'valid'), 0, x); rows, mid = smooth(rows), smooth(mid); hip = m // 3; out = []
    for i in range(m):
        t = i / (m - 1); r = np.maximum(rows[i], rows[hip] * (.80 + .16 * t) if i > hip else 0) + wide * (.35 + t); r = r + (.006 + .034 * t ** 1.3) * np.sin(folds * th + 1.7 * np.sin(2 * th + .6) + .8 * t) + .012 * t * np.sin(17 * th + 3 * t); out.append(np.stack([mid[i, 0] + r * np.cos(th), mid[i, 1] + r * np.sin(th), np.full(n, top + (foot - top) * t)], 1))
    P = np.concatenate(out); i, j = np.meshgrid(np.arange(m - 1), np.arange(n), indexing='ij'); i, j = i.ravel(), j.ravel(); a, b, c, d = i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j; f = np.concatenate([np.stack([a, c, b], 1), np.stack([a, d, c], 1)])
    f = np.concatenate([f, [(0, j, j + 1) for j in range(1, n - 1)], [((m - 1) * n, (m - 1) * n + j + 1, (m - 1) * n + j) for j in range(1, n - 1)]]); return P, f


def body(base, q, dress, pose):
    from people import AT, BONES, bent, tris, turn
    v = base.shape(q); J = np.array([base.joint(v, AT[k], ('.L', '.R')[(k + 1) % 2]) for k in range(len(BONES))]); f = tris(base.faces['body']); w = base.w / np.maximum(base.w.sum(1, keepdims=True), 1e-9)
    M = bent(J, {k: np.linalg.multi_dot([turn(*b) for b in a] + [np.eye(3)] * 2) for k, a in pose.items()}); x = np.einsum('ib,bjk,ik->ij', w, M, np.c_[v, np.ones(len(v))]); used = np.unique(f); x[:, 2] -= x[used, 2].min(); to = np.full(len(x), -1); to[used] = np.arange(len(used)); p, w = x[used], w[used]; f = to[f]; h = p[:, 2].max()
    P, F = [p], [f]; k = len(p)
    for top, foot, wide, folds in dress:
        a, b = robe(p, w, top * h, foot * h, wide, folds); P.append(a); F.append(b + k); k += len(a)
    head = p[w[:, 4] > .8]; c = (head.min(0) + head.max(0)) / 2; r = (head.max(0) - head.min(0)) / 2      # hair as a cap of locks
    t, u = np.meshgrid(np.linspace(0, 2 * math.pi, 33), np.linspace(-.25, 1, 14) * math.pi / 2); s = 1.09 + .035 * np.sin(9 * t + 5 * u) * np.cos(u); cap = np.stack([c[0] - .018 + s * r[0] * .93 * np.cos(u) * np.cos(t), c[1] + s * r[1] * 1.02 * np.cos(u) * np.sin(t), c[2] + r[2] * .22 + s * r[2] * .80 * np.sin(u)], -1); cap[..., 0] = np.minimum(cap[..., 0], c[0] + r[0] * (.45 + .3 * np.sin(u))); i, j = np.meshgrid(np.arange(13), np.arange(32), indexing='ij'); i, j = i.ravel(), j.ravel(); a = i * 33 + j
    P.append(cap.reshape(-1, 3)); F.append(np.concatenate([np.stack([a, a + 1, a + 34], 1), np.stack([a, a + 34, a + 33], 1)]) + k); return np.concatenate(P) / h, np.concatenate(F)


def horse(path):
    b = open(path, 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; g = json.loads(b[20:20 + n]); data = b[28 + n:]; size = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}; kind = {5126: '<f4', 5123: '<u2', 5125: '<u4', 5121: '<u1', 5122: '<i2', 5120: '<i1'}
    def read(k):
        a = g['accessors'][k]; q = g['bufferViews'][a['bufferView']]; at = q.get('byteOffset', 0) + a.get('byteOffset', 0); t = np.dtype(kind[a['componentType']]); c = size[a['type']]; step = q.get('byteStride') or t.itemsize * c; return np.stack([np.frombuffer(data, t, c, at + i * step) for i in range(a['count'])])
    m = [(read(q['attributes']['POSITION']).astype(float)[:, [2, 0, 1]], read(q['indices']).reshape(-1, 3).astype(int)) for q in g['meshes'][0]['primitives']]; P, F = [m[0][0]], [m[0][1]]; k = len(P[0]); hair = m[1][0]
    mane, tail = hair[(hair[:, 0] > .1) & (hair[:, 2] > 1.05)], hair[hair[:, 0] < -.5]      # cards of hair become solid locks
    for q, axis, r in ((mane, 0, .05), (tail, 2, .055)):
        e = np.linspace(q[:, axis].min(), q[:, axis].max(), 13); path = np.array([q[(q[:, axis] >= u) & (q[:, axis] <= v)].mean(0) for u, v in zip(e, e[1:])]); a = np.linspace(0, 2 * math.pi, 13)[:-1]; t = np.gradient(path, axis=0); t /= np.linalg.norm(t, axis=1)[:, None]; side = np.array([0., 1, 0]); up = np.cross(t, side); w = r * np.sin(np.linspace(.35, math.pi - .25, 12)) ** .5
        ring_ = path[:, None] + w[:, None, None] * ((.6 if axis == 0 else .9) * np.cos(a)[None, :, None] * side + (1.7 if axis == 0 else 1.) * np.sin(a)[None, :, None] * up[:, None]) * (1 + .12 * np.sin(5 * np.arange(12))[None, :, None]); i, j = np.meshgrid(np.arange(11), np.arange(12), indexing='ij'); i, j = i.ravel(), j.ravel(); A, B_, C, D = i * 12 + j, i * 12 + (j + 1) % 12, (i + 1) * 12 + (j + 1) % 12, (i + 1) * 12 + j; f = np.concatenate([np.stack([A, B_, C], 1), np.stack([A, C, D], 1)]); q = ring_.reshape(-1, 3); vol = np.einsum('ij,ij->i', q[f[:, 0]] - path.mean(0), np.cross(q[f[:, 1]] - path.mean(0), q[f[:, 2]] - path.mean(0))).sum(); P.append(q); F.append((f if vol > 0 else f[:, ::-1]) + k); k += len(q)
    return np.concatenate(P), np.concatenate(F)


if __name__ == '__main__':
    from people import Base
    base = Base(sys.argv[1]); X, Y, Z = (1, 0, 0), (0, 1, 0), (0, 0, 1); out = {}
    woman = body(base, dict(sex='female', race='caucasian', old=.05, weight=-.05, tall=.2), [(.80, .035, .012, 11)], {7: [(X, -62)], 8: [(X, 48), (Y, 20)], 10: [(Y, -70)], 13: [(Y, -14)], 15: [(Y, 20)], 4: [(Z, 22)], 1: [(X, 3)]})
    man = body(base, dict(sex='male', race='caucasian', old=.1, weight=0., tall=.3), [(.80, .36, .012, 9)], {7: [(X, -58), (Y, -10)], 9: [(Y, -35)], 8: [(X, 55), (Y, 12)], 10: [(Y, -60)], 13: [(Y, -16)], 14: [(Y, 8)], 15: [(Y, 12)], 4: [(Z, -18)]})
    for name, (v, f) in (('woman', woman), ('man', man), ('horse', horse(sys.argv[2]))):
        for d, count in enumerate((9000, 2400, 500)):
            p, t = thin(np.asarray(v), np.asarray(f), count); out[f'{name}{d}v'], out[f'{name}{d}f'] = p.astype(np.float32), t.astype(np.uint16 if len(p) < 65536 else np.uint32); print(name, d, len(p), len(t), p.min(0), p.max(0))
    np.savez_compressed(HERE / 'standing.npz', **out)
