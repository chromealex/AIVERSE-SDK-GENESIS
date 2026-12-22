"""Cars for the streets of the towns (examples/world/Cities.h), built with Blender (`pip install bpy`).

    python cars.py OUT.bin [PREVIEW.png]

Five bodies nobody sells: hatchback, saloon, off-roader, van, lorry; then what stands in a street: lamp, lantern, traffic light, bench, bin. A cage of cross sections is smoothed, windows are set into
it, wheels are cut out of it. Three details each. The file: 'GCAR', the number of cars; for a car its length, width and height
and three times (vertices, indices); then all of them: x y z in 1/1000 m and a zero (int16), normal and a zero (int8), colour and
what it is made of (uint8: 255 the paint of this car, 200 glass, 150 shining, 100 dull, 50 a white lamp, 25 a red one), indices
(uint16). x is forward, z up, the origin on the road under the middle.
"""
import math
import struct
import sys

import bpy
import bmesh
import numpy as np

KIND = {'paint': ((.6, .6, .6), 255), 'glass': ((.02, .023, .026), 200), 'trim': ((.022, .023, .025), 100), 'tyre': ((.018, .018, .019), 100), 'rim': ((.42, .43, .45), 150),
        'white': ((.75, .77, .8), 50), 'red': ((.38, .012, .01), 25), 'plate': ((.7, .7, .66), 100), 'box': ((.68, .69, .68), 100), 'hole': ((.008, .008, .008), 100),
        'steel': ((.24, .245, .25), 100), 'iron': ((.018, .026, .022), 150), 'wood': ((.17, .085, .04), 100), 'bin': ((.03, .06, .045), 100)}
MATS = {}


def mat(name):
    if name not in MATS:
        m = bpy.data.materials.new(name); m.diffuse_color = (*KIND[name][0], 1); MATS[name] = m
    return MATS[name]


def keep(name, bm, material):
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free(); o = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o)
    if material:
        me.materials.append(mat(material))
    return o


def body(stations, glass, width):
    """stations: (x, half width share, sill, middle, shoulder, top, half width of the top share). glass: (first, last, which) of cells between stations."""
    bm = bmesh.new(); rows = []
    for x, w, sill, mid, belt, top, tw in stations:
        w *= width / 2; t = tw * width / 2
        half = [(0, sill), (w * .90, sill), (w * .995, sill + .10), (w, mid), (w * .965, belt), (t, max(top - .035, belt + .004)), (t * .55, top), (0, top + .006)]
        ring = half + [(-y, z) for y, z in half[-2:0:-1]]
        rows.append([bm.verts.new((x, y, z)) for y, z in ring])
    n = len(rows[0]); cells = {}
    for i in range(len(rows) - 1):
        for k in range(n):
            f = bm.faces.new((rows[i][k], rows[i + 1][k], rows[i + 1][(k + 1) % n], rows[i][(k + 1) % n])); f.material_index = 0; cells[i, k] = f
    bm.faces.new(rows[0]); bm.faces.new(rows[-1][::-1])
    side, over = (4, n - 5), (5, 6, n - 6, n - 7)
    crease = bm.edges.layers.float.new('crease_edge')
    for i in range(len(rows) - 1):
        for k, v in ((1, .5), (4, .55), (5, .45)):
            for q in (k, (n - k) % n):
                e = bm.edges.get((rows[i][q], rows[i + 1][q]))
                if e:
                    e[crease] = v
    for i in (0, len(rows) - 1):
        for k in range(n):
            e = bm.edges.get((rows[i][k], rows[i][(k + 1) % n])); e[crease] = .35
    for first, last, which in glass:
        for i in range(first, last + 1):
            group = [cells[i, k] for k in over] if which == 'over' else []
            for some in ([group] if group else [[cells[j, k] for j in range(first, last + 1)] for k in side] if i == first else []):
                bmesh.ops.inset_region(bm, faces=some, thickness=.05 if which == 'over' else .04, depth=-.004, use_even_offset=True)
                for f in some:
                    f.material_index = 1
    for e in bm.edges:
        if len(e.link_faces) == 2 and e.link_faces[0].material_index != e.link_faces[1].material_index:
            e[crease] = .93
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    o = keep('body', bm, 'paint'); o.data.materials.append(mat('glass')); o.data.materials.append(mat('hole'))
    for p in o.data.polygons:
        p.use_smooth = True
    s = o.modifiers.new('s', 'SUBSURF'); s.levels = s.render_levels = 2
    return o


def tube(x, y, z, r, wide, material, sides=24, hole=0):
    bm = bmesh.new(); bmesh.ops.create_cone(bm, cap_ends=True, segments=sides, radius1=r, radius2=r, depth=wide)
    bmesh.ops.rotate(bm, verts=bm.verts, matrix=__import__('mathutils').Matrix.Rotation(math.pi / 2, 3, 'X')); bmesh.ops.translate(bm, verts=bm.verts, vec=(x, y, z)); return keep('tube', bm, material)


def block(x0, x1, y0, y1, z0, z1, material, round=.02):
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1)
    for v in bm.verts:
        v.co = ((x0 + x1) / 2 + v.co.x * (x1 - x0), (y0 + y1) / 2 + v.co.y * (y1 - y0), (z0 + z1) / 2 + v.co.z * (z1 - z0))
    o = keep('block', bm, material)
    if round:
        b = o.modifiers.new('b', 'BEVEL'); b.width = min(round, .4 * min(x1 - x0, y1 - y0, z1 - z0)); b.segments = 2
    return o


def wheels(o, axles, r, width, twin=()):
    parts = []
    for x in axles:
        cut = tube(x, 0, r, r + .055, width * 1.2, 'hole', 28); inner = block(x - r - .2, x + r + .2, -width / 2 + .27, width / 2 - .27, -.1, 2 * r + .4, 'hole', 0)
        b = cut.modifiers.new('d', 'BOOLEAN'); b.operation = 'DIFFERENCE'; b.object = inner; b.solver = 'EXACT'
        m = o.modifiers.new('w', 'BOOLEAN'); m.operation = 'DIFFERENCE'; m.object = cut; m.solver = 'EXACT'; m.material_mode = 'TRANSFER'
        cut['away'] = inner['away'] = True; parts += [cut, inner]
        for s in (-1, 1):
            y = s * (width / 2 - .125); t = tube(x, y, r, r, .21, 'tyre', 24); b = t.modifiers.new('b', 'BEVEL'); b.width = .025; b.segments = 2; b.limit_method = 'ANGLE'
            out = y + s * .092; parts += [t, tube(x, out, r, r * .68, .03, 'rim', 20), tube(x, out + s * .010, r, r * .16, .03, 'trim', 10)]
            for k in range(5):      # gaps between the spokes
                a = k * 2 * math.pi / 5; parts.append(tube(x + math.cos(a) * r * .42, out + s * .006, r + math.sin(a) * r * .42, r * .15, .022, 'hole', 8))
    return parts


def lamps(front, rear, width, zf, zr, tall=.15, wide=.40, plate=True, grille=(.26, .16)):
    o = []
    for s in (-1, 1):
        y = s * (width / 2 - .10 - wide / 2)
        lens = zf - .05
        o += [block(front - .34, front - .022, y - wide / 2, y + wide / 2, lens - tall / 2, lens + tall / 2, 'hole', .04), block(front - .30, front - .012, y - wide * .40, y + wide * .12, lens - tall * .34, lens + tall * .34, 'white', .03), block(front - .30, front - .016, y + wide * .18 * s - .03, y + wide * .18 * s + .05, lens - tall * .3, lens + tall * .3, 'rim', .01),
              block(rear + .005, rear + .26, y - wide / 2, y + wide / 2, zr - tall * .62, zr + tall * .62, 'red', .03), block(rear + .001, rear + .1, y - wide * .3, y + wide * .1, zr - tall * .2, zr + tall * .1, 'white', .01),
              block(front - .12, front + .012, y - .10, y + .10, .30, .38, 'rim', .02)]
    o += [block(front - .10, front + .016, -width * .30, width * .30, grille[0], grille[0] + grille[1], 'trim', .02), block(rear - .014, rear + .1, -width * .36, width * .36, .26, .38, 'trim', .02)]
    if grille[0] < .4:
        o += [block(front - .10, front + .010, -width * .22, width * .22, zf - .14, zf - .01, 'hole', .02), *[block(front - .02, front + .018, -width * .21, width * .21, zf - .12 + .04 * k, zf - .112 + .04 * k, 'rim', 0) for k in range(3)]]
    if plate:
        o += [block(front, front + .03, -.26, .26, grille[0] + .02, grille[0] + .13, 'plate', 0), block(rear - .03, rear, -.26, .26, zr - .20, zr - .09, 'plate', 0)]
    return o


def mirrors(x, width, z):
    handles = [block(x - .98 - d, x - .80 - d, s * (width / 2 + .012) - .016, s * (width / 2 + .012) + .016, z - .11, z - .085, 'trim', .006) for s in (-1, 1) for d in ((0, .92) if x < .9 else (0,))]
    return handles + [block(x - .06, x + .06, s * (width / 2 + .07) - .09, s * (width / 2 + .07) + .09, z, z + .13, 'paint', .03) for s in (-1, 1)]


def hatch():
    w = 1.78
    o = body([(-2.02, .86, .30, .52, .86, .90, .62), (-1.93, .95, .24, .55, .93, .97, .70), (-1.60, .99, .20, .58, .96, 1.40, .60), (-1.15, 1, .19, .58, .95, 1.47, .63), (-.30, 1, .19, .58, .93, 1.50, .65), (.28, 1, .19, .58, .92, 1.45, .64),
              (1.05, 1, .19, .58, .90, .97, .74), (1.60, .97, .20, .56, .80, .87, .72), (1.98, .90, .24, .50, .68, .73, .62), (2.08, .80, .28, .46, .60, .64, .55)],
             [(1, 1, 'over'), (2, 5, 'side'), (5, 5, 'over')], w)
    return [o, *wheels(o, (-1.28, 1.30), .31, w), *lamps(2.03, -1.98, w, .66, .78), *mirrors(.62, w, .93)], (4.12, w, 1.5)


def saloon():
    w = 1.83
    o = body([(-2.36, .84, .32, .55, .86, .92, .62), (-2.25, .94, .25, .58, .93, 1.02, .72), (-1.62, .99, .20, .60, .95, 1.06, .74), (-.95, 1, .19, .60, .95, 1.41, .60), (-.25, 1, .19, .60, .94, 1.45, .62), (.35, 1, .19, .60, .93, 1.41, .61),
              (1.18, 1, .19, .60, .91, .98, .74), (1.85, .97, .20, .57, .82, .89, .72), (2.28, .89, .25, .50, .68, .74, .62), (2.40, .78, .30, .46, .60, .64, .52)],
             [(2, 2, 'over'), (2, 5, 'side'), (5, 5, 'over')], w)
    return [o, *wheels(o, (-1.40, 1.45), .33, w), *lamps(2.35, -2.33, w, .67, .80), *mirrors(.72, w, .94)], (4.78, w, 1.46)


def rover():
    w = 1.90
    o = body([(-2.24, .88, .42, .66, 1.02, 1.08, .66), (-2.16, .96, .34, .70, 1.10, 1.16, .74), (-1.92, .99, .30, .72, 1.12, 1.62, .64), (-1.15, 1, .28, .72, 1.11, 1.70, .67), (-.25, 1, .28, .72, 1.09, 1.71, .68), (.35, 1, .28, .72, 1.08, 1.66, .67),
              (1.05, 1, .28, .72, 1.05, 1.13, .78), (1.70, .98, .30, .70, .98, 1.06, .77), (2.14, .93, .34, .62, .86, .92, .70), (2.24, .84, .40, .58, .76, .81, .62)],
             [(1, 1, 'over'), (2, 5, 'side'), (5, 5, 'over')], w)
    rails = [block(-1.7, .2, s * .60 - .02, s * .60 + .02, 1.70, 1.745, 'trim', .01) for s in (-1, 1)]
    return [o, *rails, *wheels(o, (-1.38, 1.40), .37, w), *lamps(2.19, -2.20, w, .82, .98, .11, .36, True, (.42, .22)), *mirrors(.70, w, 1.10)], (4.5, w, 1.74)


def van():
    w = 2.02
    o = body([(-2.95, .97, .42, .80, 1.35, 2.42, .84), (-2.88, .99, .34, .80, 1.35, 2.50, .88), (-1.5, 1, .30, .80, 1.35, 2.54, .88), (.6, 1, .30, .80, 1.33, 2.52, .87), (1.25, 1, .30, .80, 1.30, 2.44, .83),
              (2.12, .99, .30, .78, 1.22, 1.34, .82), (2.70, .94, .34, .70, 1.00, 1.08, .72), (2.84, .84, .40, .62, .86, .92, .62)],
             [(3, 4, 'side'), (4, 4, 'over')], w)
    return [o, *wheels(o, (-1.75, 1.90), .35, w), *lamps(2.80, -2.94, w, .86, 1.10, .16, .30, True, (.44, .26)), *mirrors(1.65, w, 1.35)], (5.8, w, 2.56)


def lorry():
    w = 2.40
    o = body([(1.30, .97, .60, 1.0, 1.55, 2.55, .82), (1.40, .99, .55, 1.0, 1.55, 2.62, .86), (2.35, 1, .52, 1.0, 1.52, 2.62, .86), (3.02, 1, .52, .95, 1.45, 2.52, .82), (3.38, .98, .52, .90, 1.38, 1.46, .86), (3.50, .93, .56, .84, 1.10, 1.16, .80)],
             [(1, 3, 'side'), (3, 3, 'over')], w)
    parts = [o, block(-3.6, 1.18, -1.22, 1.22, 1.02, 3.25, 'box', .03), block(-3.6, 1.6, -.45, .45, .62, 1.0, 'trim', 0), block(-3.58, -3.5, -1.1, 1.1, .50, .62, 'trim', 0)]
    for z in (1.06, 3.2):
        parts += [block(-3.62, 1.2, s * 1.215 - .02, s * 1.215 + .02, z - .04, z + .04, 'rim', 0) for s in (-1, 1)]
    return parts + [*wheels(o, (2.55,), .46, w)] + [q for q in wheels(bpy.data.objects.new('none', bpy.data.meshes.new('none')), (-2.25,), .46, w)] + lamps(3.46, -3.60, w, .80, .86, .16, .3, True, (.58, .18)) + mirrors(3.0, w + .12, 1.62), (7.1, 2.44, 3.25)


def pole(points, r0, r1, material, sides=10):
    """A tube along points, thinner to its end."""
    from mathutils import Vector
    bm = bmesh.new(); rows = []; n = len(points)
    for i, q in enumerate(points):
        q = Vector(q); d = (Vector(points[min(i + 1, n - 1)]) - Vector(points[max(i - 1, 0)])).normalized(); a = d.cross(Vector((0, 1, 0))).normalized(); b = d.cross(a); k = r0 + (r1 - r0) * i / (n - 1)
        rows.append([bm.verts.new(q + (a * math.cos(t) + b * math.sin(t)) * k) for t in (2 * math.pi * j / sides for j in range(sides))])
    for i in range(n - 1):
        for j in range(sides):
            bm.faces.new((rows[i][j], rows[i][(j + 1) % sides], rows[i + 1][(j + 1) % sides], rows[i + 1][j]))
    bm.faces.new(rows[-1]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); o = keep('pole', bm, material)
    for f in o.data.polygons:
        f.use_smooth = True
    return o


def disc(z0, z1, r0, r1, material, x=0, sides=12):
    return pole([(x, 0, z0), (x, 0, z1)], r0, r1, material, sides)


# What stands in a street; x looks at the road.
def lamp():
    curve = [(1.7 * (1 - math.cos(t)) / 1, 0, 7.4 + .75 * math.sin(t)) for t in (i * math.pi / 16 for i in range(9))]
    return [disc(0, .5, .11, .10, 'steel'), pole([(0, 0, .4), (0, 0, 4), *curve], .078, .032, 'steel'), block(1.55, 2.25, -.13, .13, 8.12, 8.21, 'steel', .03), block(1.62, 2.19, -.10, .10, 8.10, 8.125, 'white', 0)], (2.3, .3, 8.3)


def lantern():
    parts = [disc(0, .18, .20, .19, 'iron'), disc(.18, .75, .15, .09, 'iron'), disc(.75, .85, .12, .12, 'iron'), pole([(0, 0, .8), (0, 0, 2), (0, 0, 3.3)], .06, .04, 'iron'), disc(1.9, 1.98, .075, .075, 'iron'), disc(3.2, 3.32, .04, .13, 'iron'), disc(3.34, 3.80, .10, .19, 'white', sides=6), disc(3.80, 4.02, .25, .07, 'iron', sides=6), disc(4.02, 4.18, .03, .01, 'iron')]
    for k in range(6):
        a = k * math.pi / 3; parts.append(pole([(.105 * math.cos(a), .105 * math.sin(a), 3.32), (.20 * math.cos(a), .20 * math.sin(a), 3.82)], .010, .010, 'iron', 4))
    return parts, (.5, .5, 4.2)


def signal():
    parts = [disc(0, .3, .09, .08, 'steel'), pole([(0, 0, .2), (0, 0, 1.6), (0, 0, 3.4)], .055, .05, 'steel'), block(.05, .22, -.16, .16, 2.35, 3.25, 'trim', .03)]
    for z, m in ((2.52, 'hole'), (2.80, 'hole'), (3.08, 'red')):
        parts += [tube(.225, 0, z, .10, .012, m, 16)]
        parts[-1].rotation_euler = (0, 0, math.pi / 2); parts[-1].location = (.225, .225 * 0, 0); parts[-1].data.transform(__import__('mathutils').Matrix.Translation((-.225, 0, 0)))
        parts.append(block(.22, .34, -.11, .11, z + .09, z + .105, 'trim', 0))
    return parts, (.4, .4, 3.4)


def bench():
    parts = [block(-.02 + .10 * i, .06 + .10 * i, -.9, .9, .43, .465, 'wood', .008) for i in range(5)] + [block(-.10 - .025 * i, -.065 - .025 * i, -.9, .9, .54 + .115 * i, .625 + .115 * i, 'wood', .008) for i in range(3)]
    for y in (-.72, .72):
        parts += [pole([(-.02, y, 0), (.02, y, .42), (-.09, y, .55), (-.15, y, .88)], .02, .016, 'iron', 6), pole([(.44, y, 0), (.42, y, .42), (.0, y, .42)], .02, .018, 'iron', 6)]
    return parts, (.7, 1.8, .9)


def bin_():
    return [disc(.08, .78, .19, .23, 'bin', sides=16), disc(.78, .82, .25, .25, 'iron', sides=16), disc(.8205, .824, .17, .17, 'hole', sides=16), disc(0, .08, .15, .15, 'iron')], (.5, .5, .85)


CARS = [hatch, saloon, rover, van, lorry, lamp, lantern, signal, bench, bin_]


def joined(parts):
    dep = bpy.context.evaluated_depsgraph_get(); all = bmesh.new(); names = list(KIND)
    for o in parts:
        if o.get('away'):
            continue
        e = o.evaluated_get(dep); me = bpy.data.meshes.new_from_object(e); index = [names.index(m.name) if m else 9 for m in me.materials] or [9]; b = bmesh.new(); b.from_mesh(me)
        for f in b.faces:
            f.material_index = index[min(f.material_index, len(index) - 1)]
        b.to_mesh(me); b.free(); all.from_mesh(me)
    me = bpy.data.meshes.new('car'); bmesh.ops.triangulate(all, faces=all.faces); all.to_mesh(me); all.free()
    for n in names:
        me.materials.append(mat(n))
    o = bpy.data.objects.new('car', me); bpy.context.collection.objects.link(o); return o


def lean(o, count):
    c = o.copy(); c.data = o.data.copy(); bpy.context.collection.objects.link(c); ratio = count / len(o.data.polygons)
    if ratio < 1:
        d = c.modifiers.new('d', 'DECIMATE'); d.ratio = ratio
    bpy.context.view_layer.update(); me = bpy.data.meshes.new_from_object(c.evaluated_get(bpy.context.evaluated_depsgraph_get())); bpy.data.objects.remove(c)
    return me


def packed(me):
    me.set_sharp_from_angle(angle=math.radians(38)) if hasattr(me, 'set_sharp_from_angle') else None
    names = list(KIND); seen, points, index = {}, [], []; normals = me.corner_normals
    for p in me.polygons:
        (r, g, b), a = KIND[names[p.material_index]]; color = tuple(round(math.sqrt(v) * 255) for v in (r, g, b)) + (a,)
        for i in p.loop_indices:
            v = me.vertices[me.loops[i].vertex_index].co; n = normals[i].vector
            k = tuple(max(-32767, min(32767, round(c * 1000))) for c in v) + (0,) + tuple(round(c * 24) * 5 for c in n) + (0,) + color
            if k not in seen:
                seen[k] = len(points); points.append(k)
            index.append(seen[k])
    assert len(points) < 65536
    return b''.join(struct.pack('<4h4b4B', *k) for k in points), np.array(index, '<u2').tobytes(), len(points), len(index)


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    head, data, shown = b'', b'', []
    for make in CARS:
        parts, size = make(); bpy.context.view_layer.update(); o = joined(parts)
        for q in parts:
            bpy.data.objects.remove(q)
        head += struct.pack('<3f', *size); print(make.__name__, len(o.data.polygons), end=': ')
        for count in (5200, 900, 130) if len(shown) < 5 else (1500, 420, 90):
            me = lean(o, count); a, b, n, m = packed(me); head += struct.pack('<2I', n, m); data += a + b + b'\0' * (-len(b) % 4); print(n, m // 3, end='; ')
        print(); o.hide_render = True; shown.append(o)
    open(sys.argv[1], 'wb').write(b'GCAR' + struct.pack('<I', len(CARS)) + head + data)
    if len(sys.argv) > 2:
        preview(shown, sys.argv[2])


def preview(cars, path):
    s = bpy.context.scene; s.render.engine = 'CYCLES'; s.cycles.samples = 24; s.cycles.use_denoising = False; s.render.resolution_x, s.render.resolution_y = 1500, 620
    w = bpy.data.worlds.new('w'); s.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.6, .7, .85, 1)
    for n, m in MATS.items():
        m.use_nodes = True; b = m.node_tree.nodes['Principled BSDF']; b.inputs['Base Color'].default_value = (*((.25, .02, .02) if n == 'paint' else KIND[n][0]), 1); b.inputs['Roughness'].default_value = {255: .25, 200: .05, 150: .3}.get(KIND[n][1], .7); b.inputs['Coat Weight'].default_value = n == 'paint'
    for i, o in enumerate(cars):
        o.hide_render = False; o.location = (i // 5 * 6, (i % 5 - 2) * 3.4, 0); o.data.set_sharp_from_angle(angle=math.radians(38)); c = o.copy(); bpy.context.collection.objects.link(c); c.location = (-9.5 - i // 5 * 7, (i % 5 - 2) * 3.4, 0); c.rotation_euler = (0, 0, math.pi)
    bpy.ops.mesh.primitive_plane_add(size=80); sun = bpy.data.lights.new('s', 'SUN'); sun.energy = 3; sun.angle = .01; q = bpy.data.objects.new('s', sun); q.rotation_euler = (.6, .5, 0); bpy.context.collection.objects.link(q)
    c = bpy.data.cameras.new('c'); c.lens = 44; k = bpy.data.objects.new('c', c); bpy.context.collection.objects.link(k); k.location = (13.5, -9, 6.2); d = __import__('mathutils').Vector((-2.5, 0, .4)) - k.location; k.rotation_mode = 'QUATERNION'; k.rotation_quaternion = d.to_track_quat('-Z', 'Y'); s.camera = k
    s.render.filepath = path; bpy.ops.render.render(write_still=True)


main()
