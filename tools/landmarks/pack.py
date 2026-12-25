"""Grows a famous building at five details and writes them for the viewer: pack.py OUT_FOLDER name [name ...]

OUT/<name>-<detail>.bin, deflated: 'GLMK', points, corners, the middle and half the size of the box (seven float32: x y z, x y z, high above the ground), then the
points in five streams (place 3 x uint16 in shares of the box, stuff, gloss; normal as 127 n + 128 and a zero; colour as the square root of linear, a zero; place on the
stuff 2 x uint16 in 1/512 m) and the corners as uint32. Detail 4 is what is left of detail 3 after Blender's Decimate, about two thousand triangles.
"""
import importlib
import sys
import time

import bpy
import numpy as np

from kit import STUFFS, Build
from models import write

def thin(p, n, uv, c, m, f, target):
    """The far shape: points welded, faces collapsed, a colour a face."""
    bpy.ops.wm.read_factory_settings(use_empty=True); me = bpy.data.meshes.new('far'); me.from_pydata(p.tolist(), [], f.tolist()); a = me.color_attributes.new('c', 'FLOAT_COLOR', 'CORNER'); a.data.foreach_set('color', np.column_stack([c[f.ravel(), :3], np.ones(f.size)]).ravel().astype('f'))
    for k in range(len(STUFFS)):
        me.materials.append(bpy.data.materials.new(STUFFS[k]))
    me.polygons.foreach_set('material_index', m[f[:, 0]]); o = bpy.data.objects.new('far', me); bpy.context.collection.objects.link(o); bpy.context.view_layer.objects.active = o
    w = o.modifiers.new('w', 'WELD'); w.merge_threshold = .12; d = o.modifiers.new('d', 'DECIMATE'); d.ratio = min(1, target / len(f)); e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); e.calc_loop_triangles(); k = len(e.loop_triangles); tri = np.empty(k * 3, int); e.loop_triangles.foreach_get('loops', tri); vi = np.empty(len(e.loops), int); e.loops.foreach_get('vertex_index', vi); co = np.empty(len(e.vertices) * 3); e.vertices.foreach_get('co', co); co = co.reshape(-1, 3)
    col = np.empty(len(e.loops) * 4); e.color_attributes['c'].data.foreach_get('color', col); col = col.reshape(-1, 4); poly = np.empty(k, int); e.loop_triangles.foreach_get('material_index', poly); P = co[vi[tri]]; t = P.reshape(-1, 3, 3); N = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]); l = np.linalg.norm(N, axis=1); ok = np.repeat(l > 1e-6, 3); N = np.repeat(N / np.maximum(l, 1e-9)[:, None], 3, 0)[ok]; P = P[ok]
    return P, N, np.zeros((len(P), 2)), col[tri][ok], np.repeat(poly, 3)[ok], np.arange(len(P)).reshape(-1, 3)


def far(name):
    """A lattice has no surface to collapse: its far shape is built, bars and nothing else."""
    b = Build(4); sys.modules[name].build(b); return b.arrays()


if __name__ == '__main__':
    for name in sys.argv[2:]:
        for d in range(4):
            t = time.time(); b = Build(d); importlib.import_module(name).build(b); a = b.arrays(); a = (*a[:5], a[5]); print(name, d, write(f'{sys.argv[1]}/{name}-{d}.bin', *a), '%.1f s' % (time.time() - t), flush=True)
        print(name, 4, write(f'{sys.argv[1]}/{name}-4.bin', *(far(name) if hasattr(sys.modules[name], 'FAR') else thin(*a, 2400))), sorted({STUFFS[k] for k in a[4]}), flush=True)
