"""Modelling kit for the lunar hardware. Runs on Blender's Python (pip install bpy).

Metres, Y up, +Z is the front of a vehicle, the origin lies on the ground.
Every part is a bmesh: bevelled edges, lathed bodies, swept tubes, crumpled
blankets. Materials name one of the shared finishes and an optional tint.
"""
# GPU-TWIN: exempt — offline asset authoring only.
import json
import math
import struct
from pathlib import Path

import bpy  # noqa: F401  provides bmesh and mathutils outside Blender
import bmesh
import numpy as np
from mathutils import Matrix, Vector, noise

V = Vector
UP = V((0, 1, 0))
TAU = math.tau

# name: (finish in CraftTextures.h, linear tint)
FOIL, SILVER, WHITE, DARK, CELLS, GREY, BLACK, MYLAR = range(8)
PREVIEW = {DARK: .07, CELLS: .03, GREY: .35, BLACK: .02}
MATERIALS = {
    "gold": (FOIL, (1, .50, .065)),
    "amber": (FOIL, (.82, .30, .045)),
    "silverfoil": (MYLAR, (.90, .92, .98)),
    "blackfoil": (MYLAR, (.055, .055, .06)),
    "alloy": (SILVER, (1, 1, 1)),
    "steel": (SILVER, (.62, .64, .68)),
    "titanium": (SILVER, (.55, .52, .47)),
    "copper": (SILVER, (.85, .45, .25)),
    "magnesium": (WHITE, (.56, .58, .61)),
    "grey": (GREY, (1, 1, 1)),
    "darkgrey": (GREY, (.35, .35, .37)),
    "white": (WHITE, (1, 1, 1)),
    "cream": (WHITE, (.92, .86, .72)),
    "orange": (WHITE, (.82, .27, .06)),
    "red": (WHITE, (.62, .03, .03)),
    "blue": (WHITE, (.05, .13, .42)),
    "green": (WHITE, (.05, .32, .10)),
    "yellow": (WHITE, (.90, .62, .05)),
    "webbing": (WHITE, (.42, .40, .36)),
    "dark": (DARK, (1, 1, 1)),
    "black": (BLACK, (1, 1, 1)),
    "glass": (BLACK, (.5, .6, .9)),
    "cells": (CELLS, (1, 1, 1)),
}


def vec(p):
    return p if isinstance(p, Vector) else V(p)


def polar(radius, angle, y=0.):
    """Azimuth from +Z towards +X, like the footpads of the web viewer."""
    return V((radius * math.sin(angle), y, radius * math.cos(angle)))


def aim(direction, roll=0.):
    """Rotation that carries +Y onto a direction."""
    d = vec(direction).normalized()
    x = d.cross(V((0, 0, 1)) if abs(d.z) < .9 else V((1, 0, 0))).normalized()
    m = Matrix((x, d, x.cross(d))).transposed()
    return (m @ Matrix.Rotation(roll, 3, "Y")).to_4x4()


def move(*p):
    return Matrix.Translation(vec(p[0] if len(p) == 1 else p))


def turn(angle, axis):
    return Matrix.Rotation(angle, 4, axis)


class Craft:
    def __init__(self, name):
        self.name = name
        self.parts = {}
        self.frame = Matrix.Identity(4)

    # Everything added inside `with craft.at(matrix):` follows the matrix.
    def at(self, matrix):
        craft = self

        class Scope:
            def __enter__(self):
                self.old = craft.frame
                craft.frame = craft.frame @ matrix

            def __exit__(self, *_):
                craft.frame = self.old
        return Scope()

    def add(self, material, bm, crease=38., local=None):
        """Bake a bmesh with area-weighted normals split at sharp edges."""
        assert material in MATERIALS, material
        m = self.frame @ local if local is not None else self.frame
        bm.transform(m)
        if m.determinant() < 0:
            bmesh.ops.reverse_faces(bm, faces=bm.faces[:])
        bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3])
        bm.normal_update()
        limit = math.cos(math.radians(crease))
        area = {f: f.calc_area() for f in bm.faces}
        pos, nrm = self.parts.setdefault(material, ([], []))
        for f in bm.faces:
            if area[f] < 1e-10:
                continue
            for v in f.verts:
                n = V((0, 0, 0))
                for g in v.link_faces:
                    if g.normal.dot(f.normal) > limit:
                        n += g.normal * area[g]
                n = n.normalized() if n.length > 1e-12 else f.normal
                pos.append(v.co[:])
                nrm.append(n[:])
        bm.free()

    # --- solids -----------------------------------------------------------
    def box(self, material, centre, half, bevel=.008, rot=None, segments=2):
        bm = bmesh.new()
        bmesh.ops.create_cube(bm, size=2)
        h = vec(half)
        bmesh.ops.scale(bm, vec=h, verts=bm.verts[:])
        bevel = min(bevel, .45 * min(h))
        if bevel > 0:
            bmesh.ops.bevel(bm, geom=bm.edges[:], offset=bevel, segments=segments, profile=.5, affect="EDGES")
        m = move(centre)
        self.add(material, bm, local=m @ rot if rot is not None else m)

    def prism(self, material, outline, y0, y1, bevel=.01, top=None, segments=2, local=None):
        """Extrude an (x, z) outline; `top` replaces it at the upper end."""
        bm = bmesh.new()
        a = [bm.verts.new((x, y0, z)) for x, z in outline]
        b = [bm.verts.new((x, y1, z)) for x, z in (top or outline)]
        n = len(a)
        bm.faces.new(a)
        bm.faces.new(b[::-1])
        for i in range(n):
            bm.faces.new((a[i], b[i], b[(i + 1) % n], a[(i + 1) % n]))
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
        if bevel > 0:
            bmesh.ops.bevel(bm, geom=bm.edges[:], offset=bevel, segments=segments, profile=.5, affect="EDGES")
        self.add(material, bm, local=local)

    def lathe(self, material, profile, n=40, at=(0, 0, 0), axis=UP, crease=32., arc=TAU, start=0.):
        """Turn a profile of (radius, height) points round an axis."""
        bm = bmesh.new()
        closed = arc > TAU - 1e-6
        steps = n if closed else n + 1
        rings = []
        for r, y in profile:
            if r < 1e-6:
                rings.append([bm.verts.new((0, y, 0))])
            else:
                rings.append([bm.verts.new(polar(r, start + arc * i / n, y)) for i in range(steps)])
        for a, b in zip(rings, rings[1:]):
            for i in range(n):
                j = (i + 1) % steps
                q = [a[i % len(a)], a[j % len(a)], b[j % len(b)], b[i % len(b)]]
                q = [v for k, v in enumerate(q) if v not in q[:k]]
                if len(q) > 2:
                    bm.faces.new(q)
        self.add(material, bm, crease, move(at) @ aim(axis))

    def tube(self, material, a, b, ra, rb=None, n=16, bevel=.12, caps=True):
        """A straight round bar with softened rims."""
        a, b = vec(a), vec(b)
        rb = ra if rb is None else rb
        length = (b - a).length
        e, g = bevel * ra, bevel * rb
        profile = [(ra, 0), (rb, length)]
        if caps:
            profile = [(0, 0), (ra - e, 0), (ra, min(e, .3 * length)),
                       (rb, length - min(g, .3 * length)), (rb - g, length), (0, length)]
        self.lathe(material, profile, n, a, b - a, 50.)

    def ball(self, material, c, r, n=24, scale=(1, 1, 1)):
        bm = bmesh.new()
        bmesh.ops.create_uvsphere(bm, u_segments=n, v_segments=max(6, n // 2), radius=r)
        self.add(material, bm, 80., move(c) @ Matrix.Diagonal((*scale, 1)) @ turn(-math.pi / 2, "X"))

    def pipe(self, material, points, r, n=10, closed=False, bend=0., flat=None):
        """Sweep a round (or flattened) section along a line. `bend` rounds the corners."""
        p = [vec(q) for q in points]
        if bend > 0:
            out = []
            for i, q in enumerate(p):
                if not closed and i in (0, len(p) - 1):
                    out.append(q)
                    continue
                a, b = p[i - 1] - q, p[(i + 1) % len(p)] - q
                d = min(bend, .45 * a.length, .45 * b.length)
                s, e = q + a.normalized() * d, q + b.normalized() * d
                for k in range(5):
                    t = k / 4
                    out.append(s * (1 - t) ** 2 + q * 2 * t * (1 - t) + e * t * t)
            p = out
        count = len(p)
        bm = bmesh.new()
        rings, side = [], None
        for i, q in enumerate(p):
            a = p[i - 1] if closed or i else q
            b = p[(i + 1) % count] if closed or i + 1 < count else q
            d = ((q - a).normalized() if (q - a).length > 1e-9 else V()) + \
                ((b - q).normalized() if (b - q).length > 1e-9 else V())
            d.normalize()
            if side is None:
                side = d.cross(UP if abs(d.y) < .9 else V((1, 0, 0)))
            side = (side - d * side.dot(d)).normalized()
            up = d.cross(side)
            sx, sy = (r, r) if flat is None else flat
            rings.append([bm.verts.new(q + side * (sx * math.cos(TAU * k / n)) + up * (sy * math.sin(TAU * k / n)))
                          for k in range(n)])
        for i in range(count if closed else count - 1):
            a, b = rings[i], rings[(i + 1) % count]
            shift = 0
            if closed and i == count - 1:
                shift = min(range(n), key=lambda s: (b[s].co - a[0].co).length)
            for k in range(n):
                bm.faces.new((a[k], a[(k + 1) % n], b[(k + 1 + shift) % n], b[(k + shift) % n]))
        if not closed:
            bm.faces.new(rings[0][::-1])
            bm.faces.new(rings[-1])
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
        self.add(material, bm, 60.)

    def ring(self, material, c, R, r, axis=UP, n=40, m=8, arc=TAU, start=0.):
        closed = arc > TAU - 1e-6
        rot = move(c) @ aim(axis)
        steps = n if closed else n + 1
        self.pipe(material, [rot @ polar(R, start + arc * i / n) for i in range(steps)], r, m, closed)

    def sheet(self, material, corners, thickness=.002, bevel=0.):
        """A thin flat plate through three or more corners."""
        c = [vec(q) for q in corners]
        n = (c[1] - c[0]).cross(c[2] - c[0]).normalized() * thickness * .5
        bm = bmesh.new()
        a, b = [bm.verts.new(q - n) for q in c], [bm.verts.new(q + n) for q in c]
        bm.faces.new(a[::-1])
        bm.faces.new(b)
        for i in range(len(c)):
            j = (i + 1) % len(c)
            bm.faces.new((a[i], a[j], b[j], b[i]))
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
        if bevel > 0:
            bmesh.ops.bevel(bm, geom=[e for e in bm.edges], offset=bevel, segments=1, affect="EDGES")
        self.add(material, bm, 30.)

    # --- soft goods ---------------------------------------------------------
    def blanket(self, material, outline, y0, y1, top=None, cell=.06, puff=.012, crumple=.007, seed=0.,
                round_=.05, caps=(True, True), local=None):
        """A multi-layer blanket over a prism: rounded edges, sagging bays, creases."""
        bm = bmesh.new()
        top = top or outline
        low = [V((x, y0, z)) for x, z in outline]
        high = [V((x, y1, z)) for x, z in top]
        n = len(low)

        def grid(a, b, c, d):
            """Bilinear patch a-b at the bottom, d-c at the top."""
            nu = max(2, math.ceil(max((b - a).length, (c - d).length) / cell))
            nv = max(2, math.ceil(max((d - a).length, (c - b).length) / cell))
            normal = (b - a).cross(d - a)
            if normal.length < 1e-9:
                normal = (c - b).cross(d - b)
            normal.normalize()
            rows = []
            for j in range(nv + 1):
                row = []
                for i in range(nu + 1):
                    u, v = i / nu, j / nv
                    p = (a * (1 - u) + b * u) * (1 - v) + (d * (1 - u) + c * u) * v
                    edge = min(u * (b - a).length, (1 - u) * (b - a).length, v * (d - a).length, (1 - v) * (d - a).length)
                    k = min(1., edge / max(round_, 1e-6))
                    k = k * (2 - k)
                    q = p * 9 + V((seed, seed * 1.7, -seed))
                    fold = noise.noise(q) + .7 * noise.noise(q * 2.3) + .9 * (1 - 3 * abs(noise.noise(q * 1.6)))
                    p = p + normal * k * (puff + crumple * fold)
                    row.append(bm.verts.new(p))
                rows.append(row)
            for j in range(nv):
                for i in range(nu):
                    bm.faces.new((rows[j][i], rows[j][i + 1], rows[j + 1][i + 1], rows[j + 1][i]))

        centre = sum(low, V()) / n
        side = (low[1] - low[0]).cross(high[0] - low[0])
        outwards = side.dot((low[0] + low[1]) / 2 - centre) > 0
        for i in range(n):
            j = (i + 1) % n
            a, b = (i, j) if outwards else (j, i)
            grid(low[a], low[b], high[b], high[a])
        for on, ends, flip in ((caps[0], low, True), (caps[1], high, False)):
            if on:
                m = sum(ends, V()) / n
                step = 2 if n > 4 and n % 2 == 0 else 1
                if n == 4:
                    q = ends if (ends[1] - ends[0]).cross(ends[2] - ends[0]).y * (-1 if flip else 1) > 0 else ends[::-1]
                    grid(*q)
                    continue
                for i in range(0, n, step):
                    if step == 2:
                        q = [m, ends[i], ends[(i + 1) % n], ends[(i + 2) % n]]
                    else:
                        q = [m, ends[i], ends[(i + 1) % n], (ends[(i + 1) % n] + m) / 2]
                    if (q[1] - q[0]).cross(q[2] - q[0]).y * (-1 if flip else 1) < 0:
                        q = [q[0], q[3], q[2], q[1]]
                    grid(*q)
        bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=.0004)
        self.add(material, bm, 24., local)

    def quilt(self, material, half, centre=(0, 0, 0), **options):
        """A blanket over an upright box."""
        x, y, z = half
        c = vec(centre)
        self.blanket(material, [(c.x - x, c.z - z), (c.x + x, c.z - z), (c.x + x, c.z + z), (c.x - x, c.z + z)],
                     c.y - y, c.y + y, **options)

    # --- assemblies ---------------------------------------------------------
    def solar(self, hx, hz, cols, rows, back="grey", frame="alloy", gap=.006, thick=.012):
        """A cell array in the local XZ plane facing +Y."""
        self.box(back, (0, -thick, 0), (hx, thick, hz), .004)
        w, d = 2 * hx / cols, 2 * hz / rows
        for i in range(cols):
            for j in range(rows):
                self.box("cells", (-hx + (i + .5) * w, .0015, -hz + (j + .5) * d),
                         (.5 * (w - gap), .0015, .5 * (d - gap)), 0)
        r = .006
        self.pipe(frame, [(-hx, 0, -hz), (hx, 0, -hz), (hx, 0, hz), (-hx, 0, hz)], r, 6, True)

    def dish(self, material, c, axis, radius, depth, ribs=0, n=40, back=None, feed=None, feed_material="alloy"):
        """A parabolic reflector with a rolled rim, optional ribs and feed on struts."""
        steps = 7
        inner = [(radius * k / steps, depth * (k / steps) ** 2) for k in range(steps + 1)]
        self.lathe(material, inner, n, c, axis, 60.)
        self.lathe(back or material, [(r, y - .006) for r, y in inner][::-1], n, c, axis, 60.)
        rot = move(c) @ aim(axis)
        self.ring(material, rot @ V((0, depth, 0)), radius, .006, vec(axis), n, 6)
        for i in range(ribs):
            a = TAU * i / ribs
            self.pipe(material, [rot @ polar(radius * k / 4, a, depth * (k / 4) ** 2 - .01) for k in range(5)], .005, 5)
        if feed:
            tip = V((0, feed, 0))
            for i in range(3):
                self.pipe(feed_material, [rot @ polar(radius * .72, TAU * i / 3 + .5, depth * .52), rot @ tip], .004, 5)
            self.tube(feed_material, rot @ (tip * .9), rot @ (tip * 1.12), radius * .07, radius * .10, 14)

    def nozzle(self, c, throat, exit_, length, material="dark", axis=(0, -1, 0), n=36, rings=3):
        """A bell with wall thickness, stiffening bands and a chamber."""
        bell = []
        for k in range(10):
            t = k / 9
            bell.append((throat + (exit_ - throat) * math.sin(t * math.pi / 2) ** .8, length * t))
        wall = max(.004, .03 * exit_)
        inside = [(r - wall, y) for r, y in bell][::-1]
        self.lathe(material, [(throat * 1.5, -throat * 2.4), (throat * 1.7, -throat * 1.2), (throat, 0), *bell[1:],
                              (exit_, length + wall), *inside, (0, 0)], n, c, axis, 40.)
        rot = move(c) @ aim(axis)
        for k in range(1, rings + 1):
            t = .25 + .7 * k / rings
            r = throat + (exit_ - throat) * math.sin(t * math.pi / 2) ** .8
            self.ring(material, rot @ V((0, length * t, 0)), r + .002, .008, vec(axis), n, 6)

    def bolts(self, material, c, axis, radius, count, size=.006):
        rot = move(c) @ aim(axis)
        for i in range(count):
            p = polar(radius, TAU * i / count)
            self.tube(material, rot @ p, rot @ (p + V((0, size, 0))), size, size, 6, .2)

    def footpad(self, pad, radius, ankle, material="grey", bowl="alloy", ribs=8):
        """A dished pad. The sole lies 2 mm in the ground, like the native legs."""
        h = .30 * radius
        sole = [(0, -.002), (.96 * radius, -.002), (1.0 * radius, .012), (radius * 1.02, h * .92), (radius * 1.04, h),
                (radius * 1.02, h * 1.06), (radius * .98, h), (.80 * radius, .36 * h), (ankle * 2.3, .30 * h),
                (ankle * 1.7, .6 * h), (ankle * 1.2, .16)]
        self.lathe(material, sole[:4], 40, pad, UP)
        self.lathe(bowl, sole[3:], 40, pad, UP, 45.)
        for k in range(ribs):
            a = TAU * k / ribs
            self.pipe(material, [vec(pad) + polar(ankle * 1.9, a, .11), vec(pad) + polar(radius * .5, a, h * .62),
                                 vec(pad) + polar(radius * .94, a, h * .86)], .008, 6)

    def leg(self, hinge, stays, pad, radius, strut, outer="alloy", inner="steel", sleeve="grey", wrap=None, knee=.45):
        """Primary shock strut, two stays and the footpad."""
        hinge, pad = vec(hinge), vec(pad)
        foot = pad + UP * .15
        joint = foot + (hinge - foot) * knee
        axis = (hinge - foot).normalized()
        self.tube(wrap or outer, hinge, joint, strut * 1.25, n=22)
        self.tube(inner, joint, foot, strut * .82, n=20)
        for t, s in ((0, 1.5), (.09, 1.42), (-.1, 1.36)):
            q = joint + axis * t
            self.tube(sleeve, q - axis * strut * .45, q + axis * strut * .45, strut * s, n=22)
        for end in stays:
            end = vec(end)
            d = (joint - end).normalized()
            self.tube(outer, end, joint - d * strut * 1.2, strut * .52, n=12)
            self.tube(inner, end + d * .05, end + (joint - end) * .34, strut * .70, n=14)
            self.ball(sleeve, end, strut * .8, 14)
            self.box(sleeve, joint - d * strut * 1.5, (strut * .5, strut * .5, strut * .75), .006, aim(d) @ turn(math.pi / 2, "X"))
        self.ball(sleeve, hinge, strut * 1.6, 18)
        self.ball("dark", foot, strut * 1.35, 18)
        self.footpad(pad, radius, strut)


def write_glb(craft, path):
    """Positions, normals and one named material per part. The web build adds maps."""
    blob = bytearray()
    doc = dict(asset=dict(version="2.0", generator="GENESIS lunar hardware, Blender"), scene=0,
               scenes=[dict(nodes=[0])], nodes=[dict(name=craft.name, mesh=0)],
               meshes=[dict(name=craft.name, primitives=[])], materials=[], accessors=[], bufferViews=[])

    def accessor(array, kind, component, target, **extra):
        blob.extend(bytes(-len(blob) % 4))
        payload = array.tobytes()
        doc["bufferViews"].append(dict(buffer=0, byteOffset=len(blob), byteLength=len(payload), target=target,
                                       **(dict(byteStride=array.itemsize * 4) if kind == "VEC3" else {})))
        blob.extend(payload)
        doc["accessors"].append(dict(bufferView=len(doc["bufferViews"]) - 1, componentType=component,
                                     count=len(array), type=kind, **extra))
        return len(doc["accessors"]) - 1

    # 16-bit positions and 8-bit normals keep the checked-in files small.
    scale = float(max(np.abs(np.array(pos)).max() for pos, _ in craft.parts.values()))
    doc["nodes"][0]["scale"] = [scale] * 3
    doc["extensionsUsed"] = doc["extensionsRequired"] = ["KHR_mesh_quantization"]
    triangles = 0
    for material in sorted(craft.parts):
        pos, nrm = craft.parts[material]
        table = np.zeros((len(pos), 8), "<i2")
        table[:, :3] = np.round(np.array(pos) / scale * 32767)
        table[:, 4:7] = np.round(np.array(nrm) * 127)
        extra = getattr(craft, "extra", {}).get(material)       # one more number of a vertex, in the spare fourth place of its position
        if extra is not None:
            table[:, 3] = np.round(np.array(extra) / scale * 32767)
        worn = getattr(craft, "worn", {}).get(material)         # and one from 0 to 1 in the spare fourth place of its normal
        if worn is not None:
            table[:, 7] = np.round(np.clip(worn, 0, 1) * 127)
        faces = table.reshape(-1, 3, 8)
        a, b, c = (faces[:, k, :3].astype(int) for k in range(3))
        faces = faces[np.any(np.cross(b - a, c - a), axis=1)]
        finish, tint = MATERIALS[material]
        cut = [faces]
        if len(np.unique(faces.reshape(-1, 8), axis=0)) >= 65536:       # in pieces, so that the indices stay two bytes long
            cut = np.array_split(faces, -(-len(faces) // 21800))
        for piece in cut:
            table, index = np.unique(piece.reshape(-1, 8), axis=0, return_inverse=True)
            index = index.reshape(-1).astype("<u2")
            triangles += len(index) // 3
            p, n = table[:, :4], table[:, 4:].astype("i1")
            doc["meshes"][0]["primitives"].append(dict(
                attributes=dict(POSITION=accessor(p, "VEC3", 5122, 34962, normalized=True, min=p[:, :3].min(0).tolist(), max=p[:, :3].max(0).tolist()),
                                NORMAL=accessor(n, "VEC3", 5120, 34962, normalized=True)),
                indices=accessor(index, "SCALAR", 5123, 34963), material=len(doc["materials"])))
        metal = finish in (FOIL, SILVER, MYLAR)
        doc["materials"].append(dict(name=material, extras=dict(finish=finish, tint=[*tint, 1]),
                                     pbrMetallicRoughness=dict(baseColorFactor=[min(1, c * PREVIEW.get(finish, 1)) for c in tint] + [1],
                                                               metallicFactor=float(metal),
                                                               roughnessFactor=.35 if metal else .8)))
    blob.extend(bytes(-len(blob) % 4))
    doc["buffers"] = [dict(byteLength=len(blob))]
    head = json.dumps(doc, separators=(",", ":")).encode()
    head += b" " * (-len(head) % 4)
    total = 12 + 8 + len(head) + 8 + len(blob)
    Path(path).write_bytes(b"glTF" + struct.pack("<III", 2, total, len(head)) + b"JSON" + head +
                           struct.pack("<I", len(blob)) + b"BIN\0" + blob)
    return triangles
